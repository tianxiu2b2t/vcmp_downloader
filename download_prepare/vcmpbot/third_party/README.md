# third_party/slikenet

这是 **SLikeNet master**（https://github.com/SLikeSoft/SLikeNet，克隆时 HEAD 为 d5f775d）的源码，
只保留 Source/ 与许可文件。vcmpbot 用它实现 VC:MP 的 SLikeNet/RakNet 传输层。

## 为什么从 VC:MP 客户端 fork 副本换成了 master

最初内嵌的是 habi498/NPC-VCMP 里的 SLikeNet 0.1.3 旧副本（MIT/BSD），能连上服务器并完成
JOIN、聊天与 store 下载；但下载大文件时，只要链路上有 UDP 丢包，就会偶发文件内容损坏
（大小正确、SHA1 不匹配；重下每次内容不同）。本地用 1% 丢包的 UDP 代理即可稳定复现，
而直连 localhost 不会出问题。升级到 SLikeNet master（包含后续的分片包重组/可靠性修复）后，
同样的 1% 丢包代理和真实服务器下载均通过 SHA1 校验。

面向 0.4.7.0 的专用改动（RakPeer_0470.cpp、UDP 层 zlib 压缩等）不再放在本目录，而是单独放在
`../slikenet_0470/`（VC:MP 0.4.7.0 原版 fork + 修补）；本目录 master 用于 0.4.7.1 与 04rel004/04rel006。

## 对源码的必要修改

- Source/include/slikenet/version.h：RAKNET_PROTOCOL_VERSION 从 6 改为 **47**
  （VC:MP 0.4.7.1 服务端协议号）。
- Source/include/slikenet/MessageIdentifiers.h：替换为 VC:MP 客户端实际使用的消息 ID
  顺序（例如 ID_CONNECTION_REQUEST_ACCEPTED=0x16，ID_FILE_LIST_TRANSFER_HEADER=0x22）。
  不改这个顺序会和 VC:MP 服务端对不上号。
- 04rel004/04rel006 构建不修改本目录头文件，而是通过 `protocol_old/include/slikenet/` 覆盖为协议号 6、标准消息 ID 顺序（用于 `vcmpbot_old` / `vcmpbot_rel006`）。
- 只随仓库保留构建所需的源码；Source/src/crypto/ 未纳入（VC:MP 协议不使用，且其旧 OpenSSL 用法与 OpenSSL 3 不兼容）。
- 没有加入任何调试打印。

## 0.4.7.0 分支（third_party/slikenet_0470）

- 来自 VC:MP 0.4.7.0 客户端的旧 SLikeNet fork（protocol 47 + VC:MP MessageIdentifiers 顺序），
  含 `RakPeer_0470.cpp`、`RakNetSocket2_0470.cpp`、`RakNetSocket2_Berkley_0470.cpp` 中的 UDP 压缩层。
- 本仓库对接收路径的修补：解压前保存 UDP 源地址；仅在首字节为压缩包头时解压；畸形包直接丢弃
  而不是 `exit(0)`；解压缓冲释放，避免每包泄漏。
- 该 fork 仍沿用旧版的可靠性实现；0.4.7.0 在丢包环境下的可靠性尚未像 master 一样验证。

## 许可

SLikeNet 为 MIT 风格许可，另含 RakNet BSD 许可及若干第三方许可，
见本目录 license.txt 与 licenses/。
