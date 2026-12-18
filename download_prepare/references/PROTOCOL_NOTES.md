# VC:MP 下载相关协议笔记

本笔记记录 vcmpbot 资源下载用到的四套协议，以及实现中验证过的细节。配套源码在 `../vcmpbot/`，
抓包/反汇编在 `captures/`、`npc-vcmp/`。

## 1. 共同的传输层事实

- 传输层是 SLikeNet（RakNet 分支）。所有连接密码都要带结尾 NUL 字节，
  `Connect(host, port, "\0", 1)`；空密码不带 NUL 会收到 `ID_INVALID_PASSWORD`。
- 0.4.7.x：SLikeNet **protocol 47**，但 `MessageIdentifiers.h` 使用 VC:MP 重排后的顺序
  （如 `ID_CONNECTION_REQUEST_ACCEPTED=0x16`、`ID_DISCONNECTION_NOTIFICATION=0x15`、
  `ID_INVALID_PASSWORD=0x18`、`ID_FILE_LIST_TRANSFER_HEADER=0x1F`）。
- 04rel004 / 04rel006：RakNet **protocol 6**，标准 `MessageIdentifiers.h` 顺序
  （如 accepted=0x10、disconnection=0x15），但应用层包 ID 与 0.4.7.x 完全不同。
- store 文件内容由 SLikeNet `FileListTransfer` 插件推送；本工具在连接后按各版本的 ID
  发送文件请求。

## 2. VC:MP 0.4.7.1

- 加入包：`0x35`，IMMEDIATE_PRIORITY / RELIABLE / channel 0：
  - `u32be (net_ver>>1)` + 1 bit `(net_ver&1)`（net_ver=67710 = 0x1087E）
  - `u32be (build_ver>>1)` + 1 bit `(build_ver&1)`（build=0x66B660F1）
  - `StringCompressor` 编码的服务端昵称
  - `0xF0` 字节 + 1 bit 1
  - `StringCompressor` 编码 `"0000000000000000000000000000000000000001"` + 1 bit 1
  - `StringCompressor` 编码 `"0000000000000000000000000000000000000000"`
- JOIN：`0x4B`。头部为 `u8 id` + 忽略 3 字节 + `u8 player_id` + 4 个 float 边界 +
  `u8 hostLen + host` + `u8 nameLen + name`；随后是按位紧排的 zlib 块：
  1 bit 0、`u32 source_len`、1 bit 0、`u32 comp_len`、comp_len 个压缩字节。
  解压后：`u16 nFiles`；每项 `SHA1[20]` + `u32 size` + `u16 nameLen` + name + 1 个 padding bit；
  最后 `u8 has_storeurl`（为 1 时再 `u16 len + url`）。读取必须使用 BitStream 的位读，
  不能把每项当成字节对齐。
- store 请求：`0x58`，RELIABLE_ORDERED / channel 0：
  `u8 count` + 2 个 0 字节 + count 个 SHA1[20]；count=0 时再写 `u16 0`（共 5 个零）。
  本工具每批最多 255 个文件，收完一批再请求下一批。
- 聊天：`0x6A`，`u8 id + RGB 3 + 忽略 3 + u16be 长度 + 文本`。
- 玩家文本：`0x6C`，按位压缩的变体（尽力解码）。
- 服务端脚本数据：`0x6E`，`u8 id + u32be 长度 + 原始数据`。

## 3. VC:MP 0.4.7.0（protocol 47 + UDP 压缩层）

### 3.1 UDP 压缩层

收到 `OPEN_CONNECTION_REPLY_2` 之后，双向每个 UDP 数据报外层都套了一层自定义 zlib：

- 前 4 字节：`u32be(original_len / 2)`。
- 第 5 字节最高 bit：`original_len & 1`；第 5..8 字节剩余 31 bit 与第 9 字节高 2 bit
  一起表示 `compressed_len`（`compressed_len = (word2 & 0x7fffffff)*4 + ((byte8 & 0xc0)>>6)`；
  word2 为第 5..8 字节按大端读取）。
- 后面是 zlib 压缩数据整体**右移 2 bit**：第 i 个输出字节 = `(src[i] >> 2) | (low2(src[i-1]) << 6)`，
  第一个字节高 2 bit 存放 `compressed_len % 4` 的标记，最后再补 1 个字节放剩余位；
  UDP 总长 = 8 + compressed_len + 1。
- 以 0.4.7.0 服务器 accept 包为例（原始 110 字节，压缩后 49 字节）：
  头 `00 00 00 37 00 00 00 0c`，随后压缩数据。
- `third_party/slikenet_0470` 是 VC:MP 0.4.7.0 客户端的原版 SLikeNet fork，
  包含 `RakPeer_0470.cpp`、`RakNetSocket2_0470.cpp`、`RakNetSocket2_Berkley_0470.cpp`。

### 3.2 接收路径的两个坑（已修）

1. 解压路径会把栈上的 `sockaddr_in sa` 端口清成 0。压缩包因此在
   `ProcessNetworkPacket` 里显示来源 `127.0.0.1:0`，`GetRemoteSystemFromSystemAddress` 找不到
   连接，表现为“客户端解出包了但永远收不到 accepted/后续包”。修复：在解压前把 `sa` 的地址和
   端口写入 `recvFromStruct->systemAddress`。
2. 原实现遇到长度异常或 zlib 错误会 `exit(0)`，并且每个压缩包 `calloc` 的 `newdata` 从不释放。
   正式实现改为：校验头长度和实际抓包长度，异常直接丢包返回；解压后 `free(newdata)`；
   仅在首字节为 0（正常压缩包头，原始长度很小，所以前 4 字节大端最高字节为 0）时解压，
   避免把重传的未压缩离线包误当成压缩包。

### 3.3 应用层

- 加入包 `0x35`，HIGH_PRIORITY / RELIABLE / channel 0，与 0.4.7.1 的位打包格式不同：
  - `03 0d c5 32` + `u32be 67700` + `u8 nameLen` + 名字 + 1 个零 bit（对齐成 `0x00`）
    + 91 字节固定块：`0x94` + 40×`0x18` + `0xCA` + 40×`0x0C` + 9×`0x00`。
  - 该格式来自 NPC-VCMP `ConnectAsVCMPClient2` 反汇编（见 `npc-vcmp/disasm/join_0470.asm`）。
- JOIN：`0x4C`。头部与 0.4.7.1 相同（忽略 3 字节、pid、4 个边界、host/name），
  但**文件清单不压缩**：`u16 nFiles`；每项 `SHA1[20]` + `u32 size` + `u16 nameLen` + name
  + 1 个 padding bit（按位读）。本工具只读取文件列表，忽略后续字段。
- store 请求：`0x5B`，格式与 0.4.7.1 的 0x58 相同（空请求也带结尾 `u16 0`）。
- 聊天 `0x6B`、玩家文本 `0x6D`、stream `0x6F`；特殊信号 `0x4F`、出生许可 `0x53`；
  REQUEST_CLASS `0x45`、REQUEST_SPAWN `0x46`、SPAWN `0x47`。
- 已知现象：大量异常退出留下 ghost 会话后，曾观察到服务端发送 0x80 开头的 512 字节大包，
  客户端收不到 JOIN；换新 `--name` 或等 ghost 超时后恢复。该现象尚未定位到根因，
  抓包见 `captures/0470_anomaly_0x80.txt`。

## 4. 04rel004 / 04rel006（protocol 6）

### 4.1 加入包

- ID `0x98`，HIGH_PRIORITY / RELIABLE / channel 0。
- 头部 9 字节：`03 0d c5 32` + 4 字节大端版本号 + `u8 nameLen`；接着是名字原始字节、
  1 个零 bit（对齐成 `0x00`）、固定块。
  - 04rel004：版本 67000 (`00 01 05 B8`)，固定块 83 字节 = `0x94` + 40×`0x18` + `0xCA`
    + 40×`0x0C` + 1×`0x00`。
  - 04rel006：版本 67400 (`00 01 07 48`)，固定块 91 字节 = 同上再多 8 个 `0x00`
    （也就是 40 个 `0x0C` 之后共 9 个 `0x00`）。
  - 早期如果误写成 44×`0x18` + 36×`0x0C`，04rel004 服务器会回 `0xB0 0x08` 然后断开。
    `npc-vcmp/disasm/join_04rel004_006.asm` 和 `old_join_block_constants.bin` 是依据。

### 4.2 JOIN / store

- JOIN `0xAF`：头部与 0.4.7.x 相同（忽略 3 字节、`u8 pid`、4 个 float、host/name），
  然后未压缩 `u8 nFiles`；每项 `SHA1[20]` + `u8 nameLen` + name；**无 size、无 storeurl**。
- store 请求：04rel004 用 `0xB8`，04rel006 用 `0xB9`；格式都是
  `u8 count` + 2 个零字节 + count 个 SHA1；count=0 时只写 3 个零字节（没有 0.4.7.x 的结尾 u16）。
- 聊天 `0xCB`、玩家文本 `0xCD`、服务端脚本数据 `0xCF`（`u32be 长度 + 数据`）。
- 出生/class：04rel004 为 `0xA4`/`0xA5`/`0xA6`，04rel006 为 `0xA5`/`0xA6`/`0xA7`；
  特殊信号 `0xB2`、出生许可 `0xB6` 两者相同。

### 4.3 同 SHA1 去重

04rel004 服务器（114.66.10.206:8100）的 store 里有多个不同文件名但 SHA1 完全相同的条目。
服务端按 SHA1 去重，只推送每个 hash 的一份；客户端收不到其余文件名。vcmpbot 在最后的
`finalize_download()` 中遍历所有选中文件：如果目标文件缺失，但存在另一个已校验的同 SHA1 本地文件，
就复制一份（日志 `[dup]`），然后重新统计 verified/failed。

## 5. 已测试结果

- 0.4.7.1：183.234.156.54:8189，111 文件 / 188,734,191 字节，size+SHA1 全通过；
  本地 v39 和 1% 丢包代理通过。
- 04rel004：114.66.10.206:8100，217 文件 / 124,989,058 字节，SHA1 全通过
  （213 传输 + 4 个同 SHA1 补齐）。
- 0.4.7.0：本地 7 文件 store 和 40 文件 store 完整下载，SHA1 全通过。
- 04rel006：本地 7 文件 store 完整下载，SHA1 全通过。

## 6. 抓包和反汇编怎么用

```bash
# 0.4.7.0 抓包（tcpdump -i lo -n -s0 -x udp port 10012 > cap.txt）
python3 scripts/parse_0470_pcap.py captures/0470_final_client_handshake_join.txt --server-port 10012

# 重新查看 NPC join 反汇编
less npc-vcmp/disasm/join_0470.asm
less npc-vcmp/disasm/join_04rel004_006.asm
```

参考客户端源码在 `clients/`，辅助脚本在 `scripts/`。
