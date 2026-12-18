# 项目介绍

此项目用于下载 `Grand Theft Auto Vice City Multi Player`（VC:MP）服务器上的 store 资源到本地。
**本项目只做资源下载，不提供 listen/聊天监听/假客户端功能。**

当前旧的 C++ 实现位于本地 `download_prepare/vcmpbot/`（C++17 + 内嵌 SLikeNet），作为协议参考与行为对照保留；该目录已加入 `.gitignore`，不纳入仓库。
**重写目标：整个下载器用纯 Rust 重写，方便部署（单二进制、无 C/C++ 构建依赖、可跨平台）。**

## 决策（2026-12-18）

- 传输层也必须是 Rust 实现，不通过 FFI 包装 C++ SLikeNet。
- 先实现完整功能（四个版本、download 下载校验、JSONL/manifest、0.4.7.0 压缩层），
  完成一轮后再集中做测试与 bug 修复。
- 代码改动使用 git 提交分阶段记录，便于回滚；每个可编译节点都提交一次。

## 需求范围

### 目标版本

| target | VC:MP 版本 | 传输协议 | 说明 |
|---|---|---|---|
| `0471` | 0.4.7.1 | SLikeNet protocol 47 + VC:MP 重排消息 ID | 默认 |
| `0470` | 0.4.7.0 | protocol 47 + 自定义 UDP 位移 zlib 压缩层 | 注意双向压缩 |
| `rel004` | 04rel004 | protocol 6 + 标准消息 ID 顺序 | JOIN 无文件大小 |
| `rel006` | 04rel006 | protocol 6 + 标准消息 ID 顺序 | 包 ID 与 rel004 不同 |

新增 `--target` 参数选择版本（旧 C++ 版靠四个可执行文件区分）。
不覆盖 0.4.8、0.3.x 及更早版本。

### 必须实现的功能

1. **SLikeNet/RakNet 兼容传输层（纯 Rust）**
   - 离线握手：`0x05/0x06/0x07/0x08`、MAGIC、protocol 6/47、MTU、地址序列化（IP 取反）
   - 连接请求 `0x09` 走可靠性层；连接密码必须带结尾 NUL（`"\0"`）
   - 可靠性层：data/ACK/NAK 数据报头、reliable/ordered 通道、ACK/重传、分片与重组
   - 消息 ID 两套映射（0.4.7.x 的 VC:MP 重排 vs rel004/6 标准顺序）
   - 0.4.7.0：收到 `OPEN_CONNECTION_REPLY_2` 后双向每个 UDP 包套 8 字节头 + 位移 zlib
   - 支持大消息发送/接收分片（store 请求可达 255×20 字节，文件可达十几 MB）
2. **BitStream / 编码**
   - RakNet 位流（整数/浮点默认大端、位级读写）
   - `WriteCompressed/ReadCompressed` 整数压缩
   - `StringCompressor` 固定频率表 Huffman（join 昵称、FileListTransfer 文件名）
3. **应用层协议**
   - 三套 join 包（0.4.7.1 位打包；0.4.7.0/rel004/rel006 老式头 + 83/91 字节固定块）
   - JOIN 解析（0.4.7.1 zlib 压缩位流清单；0.4.7.0 未压缩 u16 清单；rel004/6 无 size）
   - store 请求（各版本 ID 不同；空请求写法不同）
   - 协议常量见 `download_prepare/vcmpbot/src/protocol.h`
4. **FileListTransfer 接收**
   - HEADER / FILE 解析；setID、文件名、索引、长度、数据
   - 服务器按 SHA1 去重时，用本地已校验的同 SHA1 文件补齐其它文件名（`[dup]`）
   - 一批最多请求 255 个文件，分批完成
5. **下载落盘**
   - 本地 SHA1/size 对比跳过、`--force`、`--only` glob
   - 先写 `.part`，SHA1/大小校验通过后原子重命名
   - 拒绝绝对路径、盘符、`..`，防止目录穿越
   - 最终全量校验，输出 verified/skipped/filled/failed 统计
6. **CLI 与输出兼容**
   - 只支持下载；`download` 子命令可省略，`listen` 会以退出码 64 拒绝
   - 地址：位置参数 `SERVER[:PORT]`、`--host HOST[:PORT]`（别名 `--server`/`--address`）、`--port`（显式指定时覆盖地址内端口）
   - 参数：`--host --port --name --password --out --only --force --list-files --manifest --jsonl --log --timeout --verbose`，另加 `--target`、`--progress-json`（别名 `--progress`）、`--progress-interval`
   - 退出码：0 成功、1 连接/协议错、2 下载超时、64 参数错；Ctrl+C 视为正常退出
   - 终端日志格式与 JSONL 类型/字段兼容旧版；`manifest.json` 字段兼容
   - 进度输出：`--progress-json` 将进度以 JSON Lines 输出到 stdout（同时写入 `--jsonl`）；`--progress-interval SEC` 控制刷新间隔（默认 0.5 秒）
   - 进度事件格式：
     - 总进度：`{"ts":...,"type":"progress","scope":"overall","files_done":...,"files_total":...,"bytes_done":...,"bytes_total":null|...,"percent":...}`
     - 文件进度：`{"ts":...,"type":"progress","scope":"file","file":"...","bytes_done":...,"bytes_total":...,"percent":...}`
     - 04rel004/04rel006 无 size 时 `bytes_total` 为 `null`，overall `percent` 按已完成文件比例 + 当前文件字节比例估算
   - 文本解码：UTF-8 优先，失败按 GBK/CP936，再失败用 `\xNN`
7. **部署**
   - 单可执行文件；只依赖少量纯 Rust crates（flate2、sha1、encoding_rs 等）
   - 目标平台优先 Linux x86_64，代码保持 Windows 可编译

## 已知问题与风险

- 没有可直接复用的 Rust RakNet/SLikeNet crate（协议 6/47、VC 消息 ID 重排、
  FileListTransfer、0.4.7.0 压缩层都需要自己实现）。
- 可靠性层必须正确处理分片、重传、ACK/NAK、有序通道；旧实现曾在 1% 丢包下传坏大文件。
- 0.4.7.0 的 UDP 压缩层有历史坑：接收前必须保留源地址、异常包丢弃、只在首字节为 0 时解压；
  另有 ghost 会话后出现 0x80 开头大包/收不到 JOIN 的未定位现象
  （`download_prepare/references/captures/0470_anomaly_0x80.txt`）。
- 0.4.7.0 原版 fork 的高丢包可靠性没有像 SLikeNet master 那样验证过。
- FileListTransfer 使用定点 Huffman + 压缩整数 + 位级字段，必须逐位兼容；
  大文件由传输层分片重组后一次性交给 FileListTransfer 逻辑。
- 04rel004/rel006 的 JOIN 没有文件大小，manifest 中 `size` 为 `null`，只校验 SHA1。
- 服务器可能按 SHA1 去重；store 清单里同 SHA1 不同文件名需要本地补齐。
- 服务端 storeurl 仅展示，文件内容仍通过 store 请求 + FileListTransfer 下发，不走 HTTP。
- 文本与文件名是原始字节（可能是 GBK），Rust 侧用 `Vec<u8>/OsString` 处理，不要先转 `String`。
- 根目录旧 ENTRY.md 曾只有 `项目用 C 实现` 两句话；历史参考文档大部分属于“中文输入支持”项目，
  与 vcmpbot 有关的只有 AGENT §10/§11 和 CHANGELOG。
- 许可证：SLikeNet 为 MIT/BSD，协议可独立重写；NPC-VCMP 为 GPLv3，只作阅读参考，不复制其代码。

## Rust 代码结构

```
src/
├── main.rs              CLI、Session 主循环、事件输出
├── progress.rs          进度接口 IProgress（Session 已实现）
├── protocols/           下载协议按版本拆分（协议 = 版本对应的消息 ID / join / 请求格式）
│   ├── mod.rs           公共类型与通用编解码，Version 分发
│   ├── 0_4_7_1.rs       VC:MP 0.4.7.1
│   ├── 0_4_7_0.rs       VC:MP 0.4.7.0（含 0470 开关）
│   ├── 04rel004.rs      VC:MP 04rel004
│   └── 04rel006.rs      VC:MP 04rel006
├── stream/              具体的传输/位流实现（不是版本协议定义）
│   ├── mod.rs           导出
│   ├── bitstream.rs     RakNet BitStream 读写、压缩整数
│   ├── string_codec.rs  固定频率表 Huffman / StringCompressor
│   ├── transport.rs     SLikeNet 兼容 UDP 传输层（握手、可靠性、分片、ACK、0470 压缩）
│   └── filelist.rs      FileListTransfer 接收与回调
├── store.rs             落盘校验、路径安全、glob、SHA1
└── text.rs              UTF-8/GBK 解码与转义
```

## 验收/测试（功能实现完成后）

- 四个本地测试服（`download_prepare/test_servers/`，端口 10112–10115）各 7 文件下载，
  `verify_manifest.py` 全部通过（size+SHA1 或仅 SHA1）
- JOIN/list-files/manifest/jsonl 输出与旧版一致
- 地址输入 `IP:端口`（位置参数和 `--host`）、`--port` 覆盖、`listen` 被拒绝、`--jsonl` 可解析
- `--only`/`--force`/重复运行跳过、退出码
- 1% 丢包代理下大文件 SHA1 通过
- 0.4.7.0 压缩层用抓包/本地服验证

## 当前进度

- [x] 调研旧 C++ 实现与协议文档
- [x] 纯 Rust 重写决策写入 ENTRY.md
- [x] Rust 初版实现：stream（BitStream/StringCompressor/传输层/FileListTransfer 含 reference push、keepalive、socket 缓冲）+ protocols（四版本）+ CLI/Session/下载校验/JSONL/manifest/0470 压缩
- [x] 真实服务器实测（2026-12-18）：
  - 04rel004 114.66.10.206:8100：217/217 文件，124,989,058 字节，SHA1 全部通过（213 个传输 + 4 个同 SHA1 补齐）
  - 0.4.7.1 183.234.156.54:8189：111/111 文件，188,734,191 字节，size+SHA1 全部通过
  - 两份 manifest 与旧样本 manifest 的文件集合完全一致；GBK 文件名需用 verify_manifest.py --gbk
  - 实测中发现并修复：数据报头是无时间戳的 sliding-window 格式；收到 accepted 后必须回 ID_NEW_INCOMING_CONNECTION；ReadCompressed/WriteCompressed 整数实际按网络序处理
- [ ] 本地四测试服（0.4.7.0 / 04rel006 等）联调
- [x] 进度输出：传输层分片进度事件、单文件/总进度节流、`--progress-json` stdout JSON Lines（2026-12-18 实测 183 与 114 单文件下载）
- [x] 下载专用 CLI 整理：移除 listen/spawn/stream 功能，支持 `IP:端口` 输入
- [x] GitHub CI：`.github/workflows/ci.yml` 运行 fmt/clippy/test/release build
- [ ] 丢包/边界 bug 修复
- 提交记录：baseline 90667d6 → ENTRY 425ee8a → 初始协议 adf41f9 → 目录重构 b80a326 → 初版实现 dabf4b4 / 6d5cf30 → 传输修复 4df10e8
