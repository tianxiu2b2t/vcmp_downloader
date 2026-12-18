# references —— 参考材料

本目录保存协议研究、抓包、参考客户端和辅助脚本。它们来自主工作区 `/develop/vcmp/game` 的
`280e2db` 快照及更早的研究过程。

## 文件说明

### `PROTOCOL_NOTES.md`

下载器涉及的四套协议（0.4.7.0 / 0.4.7.1 / 04rel004 / 04rel006）要点、加入包格式、
JOIN 格式、store 请求、0.4.7.0 UDP 压缩层与接收修复、已知问题。

### `project_docs/`

主仓库的 `AGENT.md`、`ENTRY.md`、`CHANGELOG.md` 快照，用于补充项目整体背景和当时的测试记录。

### `npc-vcmp/`

来自 [habi498/NPC-VCMP](https://github.com/habi498/NPC-VCMP)，GPLv3（见同目录 `LICENSE` 和 `ATTRIBUTIONS`）。
这些文件只用于阅读协议参考，不参与 vcmpbot 编译链接。

- `client/messages.h`、`client/messageids_0471.h`：0.4.7.x 与老版本的应用层消息 ID。
- `client/npc32.h`、`client/compress.cpp`、`client/NPCClient.cpp`：老协议 / 047 分支的加入、JOIN、store 请求和压缩逻辑参考。
- `libs/libnpc_static.a`、`libs/npcConnect.a`：反汇编用的预编译静态库（x64 Linux ELF）。
- `disasm/`：
  - `join_04rel004_006.asm`：`libnpc_static.a` 中 `ConnectAsVCMPClient` 的反汇编（0x98 老式加入包）。
  - `join_0470.asm`：`npcConnect.a` 中 `ConnectAsVCMPClient2` 的反汇编（0x35 的 0.4.7.0 加入包）。
  - `join_0471.asm`：`npcConnect.a` 中 `ConnectAsVCMPClient3` 的反汇编（0x35 的 0.4.7.1 位打包加入包）。
  - `old_join_block_constants.bin`：老加入包固定块使用的 64 字节 rodata 常量（来自 `main_npc.o`）。

重新生成反汇编（在解压后的 NPC 仓库里）：

```bash
objdump -drwC libs/x64/npcConnect.a | sed -n '/<ConnectAsVCMPClient2/,/^$/p'
objdump -drwC libs/x64/npcConnect.a | sed -n '/<ConnectAsVCMPClient3/,/^$/p'
objdump -drwC libs/x64/libnpc_static.a | sed -n '/<ConnectAsVCMPClient/,/^$/p'
```

### `captures/`

全部是 `tcpdump -n -s0 -x udp port <端口>` 文本抓包，可用 `scripts/parse_0470_pcap.py` 尝试解码
0.4.7.0 的 UDP 压缩层（其他版本会按原始头打印）。

| 文件 | 说明 |
|---|---|
| `04rel004_old_join_reference.txt` | 早期用旧 RakNet 4.082 参考客户端连 114.66.10.206:8100 的正确 0x98 加入包（40×0x18、40×0x0C） |
| `04rel004_old_join_early_slikenet.txt` | 早期 SLikeNet protocol 6 尝试（固定块误写成 44×0x18、36×0x0C），用于对比排错 |
| `0470_handshake_join.txt` | 0.4.7.0 握手 + JOIN（名称 test0470），当时接收修复后、vcmpbot 正式支持前 |
| `0470_final_client_handshake_join.txt` | 最终 `vcmpbot_0470 --list-files` 的握手 + JOIN（含 0.4.7.0 压缩层） |
| `0470_anomaly_0x80.txt` | 多次异常退出留下 ghost 后观察到的异常：大量 0x80 开头 512 字节包、JOIN 超时；根因未完全定位 |
| `0471_handshake_compare.txt` | 0.4.7.1 成功握手抓包（对比 0.4.7.0 的 accepted 包结构） |
| `04rel006_handshake_join.txt` | 最终 `vcmpbot_rel006 --list-files` 的握手 + JOIN（protocol 6，无 UDP 压缩） |

### `clients/`

早期独立测试/验证客户端源码，只作协议参考：

- `oldbot_dl_04rel004.cpp`：用 SLikeNet protocol 6 库连接 04rel004、请求 5 个文件并校验；
- `rel006_verify.cpp`：04rel006 测试客户端（版本 67400、91 字节块、store 0xB9）；
- `capture_oldjoin.cpp`：用旧 RakNet 4.082 调用 NPC 的 `ConnectAsVCMPClient`，用来抓真实老式加入包；
- `oldbot_test.cpp`：04rel004 加入/JOIN 解析的早期实验。

这些文件里硬编码了当时 `.work/` 下的库路径和输出路径；在本工作包中主要作为格式/流程参考。

### `scripts/`

- `parse_0470_pcap.py <capture.txt> [--server-port 10012]`：解析 `tcpdump -x` 文本；
  对 0.4.7.0 压缩包尝试 8 字节头 + 位移 zlib 解压，其他包按原始头显示。
- `verify_manifest.py <manifest.json> <root>`：按 manifest 校验下载目录（支持 `size: null`；
  `--gbk` 时额外尝试 GBK 路径）。
- `gen_store.py --label LABEL --out DIR [--seed S] [--sevenzip PATH] [--force]`：生成 7 个测试文件
  （含 2 个二进制 blob，7z 可选）及 manifest。

## 参考中的关键结论

- 0.4.7.0 的 UDP 压缩层是在 `OPEN_CONNECTION_REPLY_2` 之后套在双向每个 UDP 数据报外层的，
  格式见 `PROTOCOL_NOTES.md`；接收解压路径会破坏本地 `sockaddr_in` 的端口，必须先把源地址取出来。
- 0.4.7.0 的加入包 `0x35` 不使用 0.4.7.1 的位打包版本格式，而是 `ConnectAsVCMPClient2` 的老式头。
- 04rel004/04rel006 的加入包 `0x98` 固定块是 40×0x18 + CA + 40×0x0C（加尾部零），
  不是 44×0x18 / 36×0x0C。
- 04rel004/04rel006 的 JOIN 没有 size/storeurl；多次遇到同 SHA1 不同文件名时，服务端可能只发一份。
