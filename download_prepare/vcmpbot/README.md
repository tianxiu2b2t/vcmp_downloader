# vcmpbot —— VC:MP 假客户端 / 资源下载器（0.4.7.0 / 0.4.7.1 / 04rel004 / 04rel006）

一个无界面的 VC:MP 客户端（“假人”），用于：

- 进入服务器，**监听聊天**（0.4.7.1: 0x6A/0x6C；0.4.7.0: 0x6B/0x6D；04rel004/04rel006: 0xCB/0xCD）
- 监听服务端脚本数据流（0.4.7.1: 0x6E；0.4.7.0: 0x6F；04rel004/04rel006: 0xCF，即 `SendClientScriptData` / `OnClientScriptData` 对应的 stream），
  终端打印长度/文本/hex，并可把每个流原样存成 `.bin`
- **下载服务器 store 资源到本地**：自动读取 JOIN 里的文件清单（SHA1、大小；老协议可能没有大小/storeurl），
  只请求本地缺失或哈希不一致的文件，通过 SLikeNet `FileListTransfer` 收全后写入磁盘并校验
- 可选 `--spawn`：选择默认 class(0) 并请求出生（部分服务器只在出生后下发聊天/流）
- 机器可读的 JSON Lines（`--jsonl`）和文件清单（`--manifest`），方便启动器/其他工具集成

当前支持四个版本，一次构建产出四个可执行文件，用法、校验和日志格式一致：

- `vcmpbot`：VC:MP 0.4.7.1（SLikeNet protocol 47 + VC:MP 消息 ID 顺序）
- `vcmpbot_0470`：VC:MP 0.4.7.0（protocol 47 + UDP 压缩层）
- `vcmpbot_old`：VC:MP 04rel004（protocol 6 + 标准传输 ID + 老应用层协议）
- `vcmpbot_rel006`：VC:MP 04rel006（同 protocol 6，部分客户端包 ID 不同）

## 构建

依赖：CMake ≥ 3.10、支持 C++17 的编译器、zlib；Linux 需要 pthread/dl，Windows 需要 ws2_32/winmm。
SLikeNet 源码已内嵌在 `third_party/slikenet`，无需联网。

```bash
cd tools/vcmpbot
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
# Linux: build/vcmpbot (0.4.7.1)、build/vcmpbot_0470 (0.4.7.0)、
#        build/vcmpbot_old (04rel004)、build/vcmpbot_rel006 (04rel006)
# Windows: build/Release/vcmpbot.exe、vcmpbot_0470.exe、vcmpbot_old.exe、vcmpbot_rel006.exe
```

一次 CMake 构建会同时产出四个变体，并分别链接对应的 SLikeNet 变体：

- `vcmpbot`：0.4.7.1（SLikeNet master，protocol 47 + VC:MP 消息 ID 顺序）
- `vcmpbot_0470`：0.4.7.0（`third_party/slikenet_0470`，protocol 47 + 0.4.7.0 UDP 压缩层）
- `vcmpbot_old`：04rel004（SLikeNet master + `protocol_old/include` overlay：protocol 6 + 标准传输 ID）
- `vcmpbot_rel006`：04rel006（同上 SLikeNet，应用层客户端包 ID 不同）

## 用法

### 监听聊天与 stream

```bash
# 持续监听；Ctrl+C 退出
./build/vcmpbot listen --host 1.2.3.4 --port 8192 --name listenbot \
  --save-streams ./streams --jsonl ./events.jsonl --log ./bot.log

# 等 60 秒后退出
./build/vcmpbot listen --host 1.2.3.4 --port 8192 --duration 60

# 断线自动重连
./build/vcmpbot listen --host 1.2.3.4 --port 8192 --reconnect --reconnect-delay 5

# 需要出生才收得到消息的服务器
./build/vcmpbot listen --host 1.2.3.4 --port 8192 --spawn
```


### 0.4.7.0 / 04rel006 服务器

不同协议版本必须用对应的可执行文件，不能混用：

~~~bash
# 0.4.7.0（例如本地测试服 127.0.0.1:10012）
./build/vcmpbot_0470 download --host 127.0.0.1 --port 10012 --name dl0470 --out ./store_0470
./build/vcmpbot_0470 listen --host 127.0.0.1 --port 10012 --name listen0470 --save-streams ./streams_0470

# 04rel006（例如本地测试服 127.0.0.1:10013）
./build/vcmpbot_rel006 download --host 127.0.0.1 --port 10013 --name dlrel006 --out ./store_rel006
./build/vcmpbot_rel006 listen --host 127.0.0.1 --port 10013 --name listenrel006 --save-streams ./streams_rel006
~~~

### 04rel004 服务器

04rel004 服务器（例如 114.66.10.206:8100）使用老协议，必须用 `vcmpbot_old`：

~~~bash
# 下载全部 store 资源
./build/vcmpbot_old download --host 114.66.10.206 --port 8100 --name dlbot --out ./store

# 监听聊天/stream
./build/vcmpbot_old listen --host 114.66.10.206 --port 8100 --name listenbot --save-streams ./streams
~~~

04rel004 / 04rel006 的 JOIN 文件清单只有 SHA1 和文件名，**没有文件大小**，所以 `--manifest` 里
`size` 为 `null`，校验以 SHA1 为准。部分服务器的 store 有多个文件名相同内容（同一 SHA1）
的条目，服务端按 SHA1 去重只发一份；工具会自动用已校验的同 SHA1 文件补齐其余文件名
（日志中显示 `[dup] ...`），保证清单里的每个名字都落盘且 SHA1 一致。

> 提示：请在 `--name` 中使用不重复的名字；如果前一次连接异常退出，服务端可能还保留同名
> ghost 会话，立即重名连接可能会被断开，等几秒或换名即可。

### 下载服务器资源

```bash
# 下载全部 store 文件到 ./store；本地 SHA1 已经一致的自动跳过
./build/vcmpbot download --host 1.2.3.4 --port 8192 --name dlbot --out ./store

# 只看清单，不下载（写入 manifest.json 供启动器使用）
./build/vcmpbot download --host 1.2.3.4 --port 8192 --list-files --manifest manifest.json

# 只下载匹配的文件；--force 强制重下
./build/vcmpbot download --host 1.2.3.4 --port 8192 --out ./store --only 'maps/*' --only '*.txd' --force

# 限制总时长（秒），0 表示不限制；默认 300
./build/vcmpbot download --host 1.2.3.4 --port 8192 --out ./store --timeout 600
```

退出码：`0` 成功；`1` 连接/协议错误；`2` 下载超时（部分文件可能已完成）；
`64` 命令行参数错误。`Ctrl+C` 视为正常退出。

> 服务器在 JOIN 里给出的 `storeurl` 只用于展示；本工具总是通过 0x58 请求 +
> SLikeNet FileListTransfer 收取文件内容（本地 v39 上即使配置了 storeurl 服务器仍会这样下发）。
> 下载目录使用相对路径落盘，并对服务器给出的文件名做了防目录穿越校验
> （拒绝绝对路径、盘符、`..`）。文件先写 `.part`，SHA1 与大小校验通过后再重命名。

### 输出格式

终端（也会写入 `--log`）：

```
[connect] accepted by 1.2.3.4|8192
[join] pid=0 host="..." self="bot" files=2 storeurl=(none)
[chat] rgb=#FFCC00 text="hello"
[stream] len=33 text="..." hex=5354...
[player_text] pid=3 text="hi"
[file] a.txt 21 bytes sha1=OK (1/2)
[download] done: 2 ok, 0 skipped, 0 failed (2 requested)
```

JSONL（每行一个对象，`type` 字段区分）：

- `join`：`{pid, host, name, files, storeurl}`
- `chat`：`{r, g, b, text, hex}`（text 为 UTF-8/GBK 自动解码结果，hex 是原始字节）
- `stream`：`{len, text, hex, saved?}`（hex 受 `--max-hex` 限制，超长时带 `hex_truncated:true`；`saved` 是保存路径）
- `player_text`：`{pid, text}`
- `file` / `file_error` / `skip` / `download_done`
- `spawn`

文本解码策略：先严格校验 UTF-8，失败再按 GBK/CP936 转 UTF-8（Linux 用 iconv，Windows 用
`MultiByteToWideChar`），再失败则把不可解码字节写成 `\xNN`。JSONL 里的 hex 保证原始字节不丢。

## 已还原的协议要点（0.4.7.1）

底层是 SLikeNet（RakNet 分支），**协议版本号 47**；VC:MP 对 SLikeNet 的 MessageIdentifiers
做了重排（例如 `ID_CONNECTION_REQUEST_ACCEPTED=0x16`、`ID_FILE_LIST_TRANSFER_HEADER=0x1F`），
内嵌的 SLikeNet 已经是这份顺序。

1. **连接密码**：服务端按字节比较 RakPeer 密码，VC:MP 把结尾的 NUL 也算进去。
   因此即使服务器没设密码，`Connect()` 也必须传 `"\0"`（长度 1），否则收到
   `ID_INVALID_PASSWORD (0x18)`。

2. **客户端加入**：连接被接受后发 `0x35`（可靠、channel 0），payload 为：
   - `u32 = net_ver >> 1`（网络序），1 bit = `net_ver & 1`
   - `u32 = build_ver >> 1`（网络序），1 bit = `build_ver & 1`
   - SLikeNet `StringCompressor` 编码的昵称
   - `0xF0` 字节，1 bit `1`
   - StringCompressor 编码的 40 字符 `"000...001"`，1 bit `1`
   - StringCompressor 编码的 40 字符 `"000...000"`
   - 0.4.7.1：`net_ver=67710 (0x1087E)`，`build_ver=0x66B660F1`。0.4.7.0 的加入包是另一套
     格式，见下文“0.4.7.0 协议要点”。

3. **服务端 JOIN**（0x4B；以下为 0.4.7.1 格式，0.4.7.0 是 0x4C 且不压缩，见下节）：
   - `u8 id` 后忽略 3 字节，`u8 player_id`，4 个 float 边界（网络序）
   - `u8 host_len + host`，`u8 name_len + name`
   - 2 bit 包裹的 zlib 数据：1 bit 0、`u32 src_len`、1 bit 0、`u32 comp_len`、压缩字节
   - 解压后：`u16 nFiles`；每个文件 `SHA1[20]`、`u32 size`、`u16 name_len`、name、**额外 1 bit**；
     最后 `u8 has_storeurl`（1 时再 `u16 len + url`）。多项之间按位紧排，必须用 BitStream 读写。

4. **请求 store 文件**（客户端 → 服务端 `0x58`；0.4.7.0 为 `0x5B`，格式相同；可靠有序、channel 0）：
   `u8 count` + 2 个 0 字节 + count 个 20 字节 SHA1；完全不需要文件时写
   `u8 0` + 2 个 0 字节 + `u16 0`。服务器随后用 SLikeNet `FileListTransfer`
   推送文件内容；本工具每个批次最多请求 255 个文件。

5. **聊天**（服务端 → 客户端 0x6A，0.4.7.0 为 0x6B）：
   `u8 id`、RGB 3 字节、忽略 3 字节、`u16be 长度`、文本字节。
   （0x6C 是另一种按位压缩的玩家文本，本工具只做尽力解码并原样输出。）

6. **服务端脚本数据 stream**（0x6E，0.4.7.0 为 0x6F）：
   `u8 id`、`u32be 长度`、原始字节。VC:MP 服务端 `SendClientScriptData`
   （插件 API）发出的就是它；不少服务器的聊天/自定义协议走这条通道，所以
   `--save-streams` 会保存原始流，业务层格式由使用者自行解析。

如果后续需要让假人自己发聊天/指令，目前只实现了可选的选择 class(0) 与出生
（`0x42/0x43/0x44` 及其响应），没有实现移动/载具同步、登录脚本交互、HTTP storeurl 下载。

## 0.4.7.0 协议要点

- 传输层仍是 SLikeNet/RakNet protocol 47 + VC:MP 消息 ID 顺序，但从收到 `OPEN_CONNECTION_REPLY_2`
  之后，**双向每个 UDP 包**外层都多了一层 zlib：
  - 前 4 字节大端 = 原始长度/2；第 5 字节最高位 = 原始长度低 bit；
  - 第 5..8 字节的其余 31 bit = 压缩长度/4，第 9 字节最高 2 bit = 压缩长度%4；
  - 压缩数据每字节右移 2 bit，低 2 bit 拼到下一字节的高 2 bit，最后多 1 字节放剩余位。
  - `third_party/slikenet_0470` 基于 VC:MP 0.4.7.0 原版 SLikeNet fork，含这套收发实现。
  - 本工具修复了该 fork 接收路径的问题：解压前保存 UDP 源地址（否则本地 sockaddr 的端口会被清零，
    所有压缩包因找不到目的连接而被丢弃）；异常包不再 `exit(0)`，也不再每包泄漏 `newdata`；
    另外只在首字节为 0（正常压缩包头）时才解压，避免重传的未压缩离线包被误当成压缩包。
- 客户端加入 `0x35` 不是 0.4.7.1 的位打包格式，而是老式头：
  `03 0d c5 32` + `u32be 67700` + `u8 nameLen` + 名字 + `00` + 83 字节固定块 + 8 个额外 `00`
  （共 91 字节块；与 NPC-VCMP 的 `ConnectAsVCMPClient2` 一致）。
- 服务端 JOIN `0x4C`：头部字段与 0.4.7.1 相同，但**文件清单不压缩**：`u16 nFiles`，
  每项 `SHA1[20]` + `u32 size` + `u16 nameLen` + name + **1 个 padding bit**（按位紧排）。
  工具只读取文件列表，忽略其余尾部数据。
- store 请求 `0x5B` 与 0.4.7.1 格式相同（空请求仍带结尾 `u16 0`）；聊天 `0x6B`、玩家文本 `0x6D`、
  stream `0x6F`；可选出生：REQUEST_CLASS `0x45`、REQUEST_SPAWN `0x46`、SPAWN `0x47`，
  SPECIAL_SIGNAL `0x4F`、SPAWN_GRANTED `0x53`。
- FileListTransfer 由 `third_party/slikenet_0470` 提供；本工具的本地 0.4.7.0 测试服（7 个文件与
  40 个文件两种 store）都通过完整 SHA1 校验。

## 04rel004 / 04rel006 协议要点

- 传输层：SLikeNet/RakNet **protocol 6**，标准消息 ID 顺序（`ID_CONNECTION_REQUEST_ACCEPTED=0x10`）。
  `protocol_old/include/slikenet/` 只覆盖 `version.h`（协议号 6）和 `MessageIdentifiers.h`（标准顺序），
  其余 SLikeNet 源码与 0.4.7.1 共用同一份。连接密码同样要带结尾 NUL（传 `"\0"` 长度 1）。
- 客户端加入（0x98，HIGH_PRIORITY / RELIABLE / channel 0）：
  - `u8 0x98`
  - 9 字节头：`03 0d c5 32 00` + 3 字节大端版本号（REL004=67000 → `01 05 b8`；REL006=67400 → `01 07 48`）+ `u8 名字长度`
  - 名字原始字节
  - 1 个零 bit（对齐到下一个字节）
  - 固定块：`94` + 40×`18` + `CA` + 40×`0C`；04rel004 到此 83 字节结束，04rel006 再补 8 个 `00`（共 91 字节）
- 服务端 JOIN（0xAF）：与 0.4.7.1 相同的头部（忽略 3 字节、`u8 pid`、4 个 float 边界、
  `u8 hostlen+host`、`u8 namelen+name`），随后**未压缩** `u8 nFiles`，每个文件
  `SHA1[20]` + `u8 namelen` + name；没有 size、没有 storeurl。
- 请求 store（04rel004 为 0xB8，04rel006 为 0xB9；RELIABLE_ORDERED channel 0）：`u8 count` + 2 个零字节 + count 个 SHA1；
  不需要文件时只写 3 个零字节（没有 0.4.7.1 末尾的 u16 0）。
- 聊天 0xCB（同 0x6A 格式）、玩家文本 0xCD、服务端脚本数据 0xCF（`u32be 长度 + 数据`）。
- 可选出生：04rel004 为 REQUEST_CLASS 0xA4 / REQUEST_SPAWN 0xA5 / SPAWN 0xA6，
  04rel006 为 0xA5 / 0xA6 / 0xA7；SPECIAL_SIGNAL 0xB2、SPAWN_GRANTED 0xB6 两者相同
  （尽力而为，未做完整登录流程）。
- 04rel006 的 JOIN 文件清单格式与 04rel004 相同（无文件大小），只是加入包版本号和请求包 ID 不同。

## 限制与已知问题

- **支持 0.4.7.0 / 0.4.7.1 / 04rel004 / 04rel006**；其余版本（如 0.4.8、0.3.x）未实现。
- **丢包可靠性**：0.4.7.1、04rel004、04rel006 使用 SLikeNet master（旧 fork 在丢包时会偶发
  文件内容损坏，升级后在 1% 丢包代理与真实服务器上都通过 SHA1 校验）。0.4.7.0 因为要保留
  它专用的 UDP 压缩层，使用的是 VC:MP 0.4.7.0 原版 SLikeNet fork；本地/正常网络已验证，
  高丢包远程环境的可靠性尚未像 master 那样验证。
- **04rel004 / 04rel006 无文件大小**：JOIN 清单没有 size，`manifest.json` 中为 `null`，
  只校验 SHA1。
- **重复 SHA1 的 store 条目**：服务端按 SHA1 去重只发一份时，工具会用已校验的同 SHA1
  本地文件补齐其余文件名（同一内容），日志 `[dup]` 可查。
- `--spawn` 是尽力而为：选择 class 0 → 请求出生 → SPAWN；各版本包 ID 见协议要点。
  有登录/选人脚本的服务器可能不按此流程响应。
- 服务端头像/名字等其它包未解析；`--verbose` 可打印所有未处理包 ID。
- 大规模 store：每批 255 个文件，收完一批再发下一批；依赖服务器支持多次请求/推送。
- 不持久化去重；重跑时用本地文件 SHA1 对比（`--force` 可跳过该优化）。

## 第三方与许可

- `third_party/slikenet`：SLikeNet master（SLikeSoft/SLikeNet，0.1.3 之后的维护分支）源码；
  默认头文件按 VC:MP 0.4.7.1 改为协议号 47 + VC:MP 消息 ID 顺序；
  `protocol_old/include` 覆盖为标准协议号 6 + 标准消息 ID 顺序用于 04rel004/04rel006。
  MIT + RakNet BSD 许可，许可文本见同目录 `license.txt`、`licenses/`。
- `third_party/slikenet_0470`：VC:MP 0.4.7.0 原版 SLikeNet fork（含 `RakPeer_0470.cpp`、
  `RakNetSocket2_0470.cpp`、`RakNetSocket2_Berkley_0470.cpp` 的 UDP 压缩层；协议号 47 + VC:MP
  消息 ID 顺序）。本仓库对接收路径做了源地址保存、异常包不退出、内存释放等修补，见上节。
- 协议 ID、包格式与若干行为参考了 NPC-VCMP 的实现与实测抓包；本工具的源码是独立编写的。
