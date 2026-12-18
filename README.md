# vcmp_downloader

[![CI](https://github.com/tianxiu2b2t/vcmp_downloader/actions/workflows/ci.yml/badge.svg)](https://github.com/tianxiu2b2t/vcmp_downloader/actions/workflows/ci.yml)

纯 Rust 实现的 VC:MP（GTA Vice City Multiplayer）服务器 store 资源下载器。

它重写了原 C++ 版本 `download_prepare/vcmpbot` 中的下载功能，不依赖 C/C++ 构建，也不嵌入/链接 SLikeNet，目标是单二进制部署。**本项目只做资源下载，不提供 listen/聊天监听/假客户端功能。**

- 仓库：<https://github.com/tianxiu2b2t/vcmp_downloader>
- 版本：v0.1.0

## 功能

- 支持四个协议版本：
  - `0471`：VC:MP 0.4.7.1（SLikeNet protocol 47 + VC:MP 重排消息 ID）
  - `0470`：VC:MP 0.4.7.0（protocol 47 + 自定义 UDP 位移 zlib 压缩层）
  - `rel004`：VC:MP 04rel004（protocol 6 + 标准消息 ID）
  - `rel006`：VC:MP 04rel006（protocol 6 + 标准消息 ID，包 ID 与 rel004 不同）
- 纯 Rust SLikeNet/RakNet 客户端子集：
  - 离线握手、连接请求（密码带 NUL）、数据报头、ACK/NAK
  - reliable / reliable-ordered、重传、分片与重组、keepalive、断线检测
- 下载服务器 store：
  - 解析 JOIN 中的文件清单（SHA1，部分版本含 size）
  - 只请求本地缺失或 SHA1 不一致的文件，每批最多 255 个
  - 通过 FileListTransfer 接收文件（含大文件分片、reference push）
  - SHA1/大小校验，先写 `.part` 再原子重命名
  - 服务器按 SHA1 去重时，用本地同 SHA1 文件补齐其它文件名
  - 拒绝绝对路径、盘符和 `..` 路径穿越
  - `--only` glob、`--force`、重复运行跳过
- 输出：
  - 人类可读终端日志、`--log` 文件
  - JSON Lines 事件（`--jsonl`）
  - `manifest.json` 文件清单
  - 总体/单文件进度 JSON（`--progress-json` 输出到 stdout）
- 单可执行文件，优先 Linux x86_64，代码保持 Windows 可编译

## 构建

要求 Rust 1.85+（edition 2024）。依赖：

- `flate2 = "=1.1.10"`（rust_backend，纯 Rust zlib）
- `sha1`
- `encoding_rs`
- `libc`

```bash
cargo build --release
# 离线环境：
cargo build --release --offline

# 产物
./target/release/downloader
```

CI 使用 stable Rust 运行 `cargo fmt --check`、`cargo clippy`、`cargo test` 和 release 构建。

## 快速开始

### 下载 store

```bash
# 支持直接粘贴 "IP:端口"
./target/release/downloader download 144.217.243.82:2021 --out ./store

# 04rel004 服务器示例
./target/release/downloader download 114.66.10.206:8100 --target rel004 --out ./store_004

# 0.4.7.1 服务器示例（可以省略 download 子命令）
./target/release/downloader 183.234.156.54:8189 --target 0471 --out ./store_471

# 也可以继续使用 --host / --port
./target/release/downloader download --host 183.234.156.54 --port 8189 --out ./store_471

# --host 本身也支持 IP:端口
./target/release/downloader --host 183.234.156.54:8189 --out ./store_471
```

不同版本必须用对应的 `--target`，默认是 `0471`。每次建议使用不同的 `--name`；服务端可能保留同名 ghost 会话。

### 进度 JSON

```bash
./target/release/downloader 183.234.156.54:8189 \
  --name dlbot \
  --out ./store \
  --progress-json \
  --progress-interval 0.5
```

- `--progress-json`（别名 `--progress`）：把进度 JSON Lines 打印到 stdout
- `--progress-interval SEC`：刷新间隔，默认 `0.5` 秒
- 进度事件同时也会写入 `--jsonl` 指定的文件
- 普通人类日志仍会输出到 stdout，进度 JSON 与其混在一起；可用 `grep '"type":"progress"'` 或 `jq` 过滤

总进度示例：

```json
{"ts":1797631225571,"type":"progress","scope":"overall","files_done":0,"files_total":1,"bytes_done":0,"bytes_total":13314098,"percent":0.00}
```

单文件进度示例：

```json
{"ts":1797631225749,"type":"progress","scope":"file","file":"zzpcad_unp.7z","bytes_done":1048576,"bytes_total":13314098,"percent":7.88}
```

说明：

- 0.4.7.0 / 0.4.7.1 的 JOIN 带文件大小，所以 overall `bytes_total` 有值，百分比按字节计算。
- 04rel004 / 04rel006 的 JOIN 没有 size：单文件 `bytes_total` 从 FileListTransfer 的文件头读取；overall `bytes_total` 为 `null`，overall `percent` 按“已完成文件 + 当前文件比例”估算。
- 大文件在分片接收过程中持续上报，不需要等完整文件到达。
- 小文件（未分片）在完成时直接上报 `100.00`。

## 命令行参数

| 参数 | 说明 |
|---|---|
| `SERVER[:PORT]` | 位置参数形式的服务器地址，如 `144.217.243.82:2021`；不写端口默认 8192 |
| `download` | 可选子命令，等价于直接运行 |
| `--host H[:PORT]` | 服务器 IPv4/主机名/域名，端口可直接写在地址里；别名 `--server`、`--address` |
| `--port P` | 服务器 UDP 端口，默认 `8192`；显式指定时覆盖地址内端口 |
| `--target VER` | `0471`（默认）/`0470`/`rel004`/`rel006` |
| `--name NAME` | 假客户端昵称，默认 `vcmpbot` |
| `--password PW` | 服务器密码 |
| `--out DIR` | 下载目录（`--list-files` 时可省） |
| `--only PATTERN` | 只下载匹配的 store 路径（glob，可重复；支持 `*`/`?`） |
| `--force` | 即使本地 SHA1 一致也重新下载 |
| `--list-files` | 只打印 JOIN 文件清单，不下载 |
| `--manifest FILE` | 写出 JSON 文件清单 |
| `--timeout SEC` | 总超时，默认 300，0 表示不限制 |
| `--progress-json` | 将进度 JSON Lines 输出到 stdout |
| `--progress-interval SEC` | 进度刷新间隔，默认 0.5 |
| `--jsonl FILE` | 追加事件 JSON Lines |
| `--log FILE` | 追加人类可读日志 |
| `--verbose` | 输出所有收到包 ID 与附加调试信息 |
| `-h`, `--help` | 帮助 |
| `--version` | 版本信息 |

退出码：`0` 成功、`1` 连接/协议错误、`2` 下载超时、`64` 参数错误。`Ctrl+C` 视为正常退出。

## 输出文件

### manifest.json

```json
{
  "server": "183.234.156.54:8189",
  "hostname": "Cops vs Criminal",
  "storeurl": "",
  "files": [
    {"name": "drift_unp.7z", "size": 4729934, "sha1": "0dc87f6e42694de435c173e844cd1bdb261062d0"}
  ]
}
```

04rel004 / 04rel006 的 `size` 为 `null`，只按 SHA1 校验。

### JSONL 事件

常见 `type`：`join`、`skip`、`file`、`file_error`、`dup`、`download_done`，以及进度事件 `progress`。

## 校验

使用参考脚本校验下载目录（脚本来自本地参考目录 `download_prepare/`，不随仓库分发）：

```bash
python3 download_prepare/references/scripts/verify_manifest.py \
  ./manifest_471.json ./store_471

# 04rel004 有 GBK 文件名，需要 --gbk：
python3 download_prepare/references/scripts/verify_manifest.py --gbk \
  ./manifest_004.json ./store_004
```

2026-12-18 实测结果：

| 服务器 | 版本 | 文件数 | 总字节数 | 校验 |
|---|---|---:|---:|---|
| 183.234.156.54:8189 | 0.4.7.1 | 111 | 188,734,191 | 111/111，size+SHA1 通过 |
| 114.66.10.206:8100 | 04rel004 | 217 | 124,989,058 | 217/217，SHA1 通过（213 传输 + 4 同 SHA1 补齐） |

进度功能实测：

- 183 服务器 13,314,098 字节的 `zzpcad_unp.7z`：单文件进度持续更新到 100%，SHA1 通过。
- 114 服务器 5,568,964 字节的 `iroh_unp.7z`：`bytes_total:null` 下 overall percent 随当前文件比例增长到 100%。

## 项目结构

```text
src/
├── main.rs              CLI、Session、下载/进度主逻辑
├── progress.rs          进度接口 IProgress（Session 已实现）
├── protocols/           按版本拆分的下载协议定义
│   ├── mod.rs           公共类型与通用编解码，Version 分发
│   ├── 0_4_7_1.rs       0.4.7.1
│   ├── 0_4_7_0.rs       0.4.7.0
│   ├── 04rel004.rs      04rel004
│   └── 04rel006.rs      04rel006
├── stream/              底层流与传输实现（不是版本协议定义）
│   ├── bitstream.rs     RakNet BitStream、压缩整数
│   ├── string_codec.rs  Huffman / StringCompressor
│   ├── transport.rs     SLikeNet 兼容 UDP 传输层
│   └── filelist.rs      FileListTransfer 接收端
├── store.rs             落盘校验、路径安全、glob、SHA1
└── text.rs              UTF-8/GBK 文本处理
```

`download_prepare/` 是本地参考目录，已加入 `.gitignore`，不纳入仓库；里面保留原 C++ 实现、协议笔记、抓包、测试服务器和样本 manifest。

## 实现要点

- 数据报头采用 SLikeNet 默认的 sliding-window 格式（无 timestamp）：`1 字节 flags + 3 字节 datagramNumber`，ACK/NAK 同样无 timestamp。
- 收到服务端 `ID_CONNECTION_REQUEST_ACCEPTED` 后，客户端必须回发 `ID_NEW_INCOMING_CONNECTION`，服务端才会进入 CONNECTED 并处理 JOIN。
- `WriteCompressed/ReadCompressed` 整数按网络序字节处理，不是原生小端。
- 0.4.7.0 在 `OPEN_CONNECTION_REPLY_2` 后双向每个 UDP 包套 8 字节头 + 位移 zlib。
- 大文件由传输层分片重组；传输层额外产生分片进度事件，FileListTransfer 文件头在首分片即可解析文件名和大小。
- 04rel004 / 04rel006 JOIN 无文件大小，需要同 SHA1 补齐逻辑。

## 已知限制

- 不支持 0.4.8、0.3.x 及更早版本。
- 只支持下载，不提供 listen/聊天监听/假客户端功能；`listen` 子命令会被拒绝。
- 服务端 storeurl 仅展示，文件仍通过 store 请求 + FileListTransfer 下发，不实现 HTTP 下载。
- 0.4.7.0 原版 SLikeNet fork 的高丢包可靠性尚未像 SLikeNet master 那样验证。
- 本地四测试服（0470 / rel006 等）的完整回归仍待补充。

## 参考与许可

- SLikeNet（RakNet 分支）：MIT/BSD，协议可以独立重写。
- NPC-VCMP：GPLv3，仅作阅读参考，不链接、不复制其代码。
- 原 C++ 实现与协议研究材料位于本地 `download_prepare/`（已忽略，不随仓库分发）。

---

开发检查：

```bash
cargo fmt --all
cargo clippy --offline --all-targets
cargo build --release --offline
```

