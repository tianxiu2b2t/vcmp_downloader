# VC:MP 资源下载器工作包（download_prepare）

这是从主工作区 `/develop/vcmp/game`（快照 commit `280e2db`，2026-12-18）整理出来的一个自包含目录，
用于在另一个工作目录继续开发或研究 **服务器 store 资源下载**。包含：

- 完整可构建的 `vcmpbot` 源码（四个协议版本：0.4.7.0 / 0.4.7.1 / 04rel004 / 04rel006）
- 四个版本的 Linux 预编译二进制（`prebuilt/linux-x86_64/`）
- 协议笔记、抓包、NPC-VCMP 参考源码/反汇编、测试客户端和辅助脚本
- 四个带测试资源的本地 VC:MP 服务器（`test_servers/`）
- 两个真实服务器下载样本的 manifest / 日志（`samples/`，不含大体积 payload）

`download_prepare` 是一个导出快照，没有提交到主仓库；可以直接复制/移动到新的工作目录。

## 目录结构

```
download_prepare/
├── README.md                    本文件
├── vcmpbot/                     下载器源码（与原 tools/vcmpbot 相同，不含 build/）
├── prebuilt/linux-x86_64/       四个已编译的 Linux 可执行文件
├── references/                  协议和实现参考（见 references/README.md）
│   ├── PROTOCOL_NOTES.md
│   ├── project_docs/            主仓库 AGENT.md / ENTRY.md / CHANGELOG.md 快照
│   ├── npc-vcmp/                NPC-VCMP 相关源码、静态库、join 反汇编
│   ├── captures/                tcpdump -x 抓包文本
│   ├── clients/                 参考测试客户端源码
│   └── scripts/                 抓包解析、manifest 校验、测试 store 生成脚本
├── test_servers/                四个本地测试服（各带 7 个测试资源）
└── samples/                     真实下载的 manifest / 日志样本
```

## 快速开始

### 1. 构建

依赖：CMake ≥ 3.10、C++17 编译器、zlib，以及 Linux 下的 pthread/dl（Windows 下 ws2_32/winmm）。
SLikeNet 和 0.4.7.0 用的旧 fork 都已经放在 `vcmpbot/third_party/` 里，构建不需要联网。

```bash
cd download_prepare
cmake -S vcmpbot -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
# 输出：build/vcmpbot、build/vcmpbot_0470、build/vcmpbot_old、build/vcmpbot_rel006
```

`prebuilt/linux-x86_64/` 里已经有同一份源码编译好的版本，可以直接使用。

### 2. 启动本地测试服务器

四个测试服端口分别是 10112–10115（这样不会和原工作区里可能还开着的 10012/10013 冲突）。
每个目录里的服务端都只读取 `store/`；改了 store 后需要停止并重启服务端才会重新生成 JOIN 文件清单。

```bash
# 四个终端分别启动（root 下运行时需要 -allow-server-runas-root）
cd download_prepare/test_servers/v470    && ./mpsvrrel64 -allow-server-runas-root
cd download_prepare/test_servers/v471    && ./mpsvrrel64 -allow-server-runas-root
cd download_prepare/test_servers/rel004  && ./mpsvrrel64 -allow-server-runas-root
cd download_prepare/test_servers/rel006  && ./mpsvrrel64 -allow-server-runas-root
```

### 3. 下载测试资源

```bash
# 0.4.7.0
./prebuilt/linux-x86_64/vcmpbot_0470 download --host 127.0.0.1 --port 10112 \
  --name dl470_$RANDOM --out /tmp/store470
# 0.4.7.1
./prebuilt/linux-x86_64/vcmpbot download --host 127.0.0.1 --port 10113 \
  --name dl471_$RANDOM --out /tmp/store471
# 04rel004
./prebuilt/linux-x86_64/vcmpbot_old download --host 127.0.0.1 --port 10114 \
  --name dl004_$RANDOM --out /tmp/store004
# 04rel006
./prebuilt/linux-x86_64/vcmpbot_rel006 download --host 127.0.0.1 --port 10115 \
  --name dl006_$RANDOM --out /tmp/store006
```

下载后可用 `references/scripts/verify_manifest.py` 对照 `test_servers/<版本>/resources_manifest.json` 校验：

```bash
python3 references/scripts/verify_manifest.py \
  test_servers/v470/resources_manifest.json /tmp/store470
```

请每次使用不同的 `--name`。如果上一次连接异常退出，服务端可能暂时保留同名 ghost 会话，
同名立即重连会被断开；等几秒或换一个名字即可。

## 下载相关代码在哪

| 位置 | 作用 |
|---|---|
| `vcmpbot/src/main.cpp` | `Session`、参数解析、连接、下载流程（`prepare_download` / `send_store_request` / `send_batch` / `after_batch_done` / `OnFile` / `finalize_download` / `fill_duplicate` / `write_manifest`） |
| `vcmpbot/src/join.cpp` | 四个版本的加入包编码和 JOIN 解析（0.4.7.1 压缩清单、0.4.7.0 未压缩清单、04rel004/006 清单） |
| `vcmpbot/src/protocol.h` | 各版本应用层消息 ID 和版本号 |
| `vcmpbot/src/text.cpp` | UTF-8 / GBK 文本解码与 JSON 转义 |
| `vcmpbot/third_party/slikenet/` | SLikeNet master（0.4.7.1 用；04rel004/006 通过 overlay 改成 protocol 6） |
| `vcmpbot/third_party/slikenet_0470/` | VC:MP 0.4.7.0 原版 SLikeNet fork + UDP 压缩层 |
| `vcmpbot/protocol_old/include/` | 覆盖 `version.h`/`MessageIdentifiers.h` 为 protocol 6 + 标准消息顺序 |
| `vcmpbot/CMakeLists.txt` | 四个目标及其 SLikeNet 变体链接关系 |

下载主流程要点：

1. 连接（`Connect` 的密码带结尾 NUL）→ 收到 accepted 后发对应版本的加入包。
2. 解析 JOIN 得到 store 文件清单（SHA1，部分版本还有 size）。
3. `prepare_download()` 与本地文件比较：缺失或 SHA1 不一致的进入 pending（每批最多 255 个）。
4. 发 store 请求（各版本 ID 不同）；服务器通过 SLikeNet `FileListTransfer` 推送文件。
5. `OnFile()` 校验 SHA1（有 size 时也校验 size），写 `.part` 后原子改名。
6. 最后 `finalize_download()` 重新验证所有选中文件；如果服务器按 SHA1 去重导致部分名字没发，
   会用本地同 SHA1 的已校验文件补齐（`[dup]` 日志）。

参数、输出格式、JSONL 字段详见 `vcmpbot/README.md`。

## 参考材料

- **协议说明**：`references/PROTOCOL_NOTES.md`（四个版本的加入包、JOIN、store 请求、传输层差异、
  0.4.7.0 源地址 bug 与修复、已知问题）。
- **NPC-VCMP 参考**：`references/npc-vcmp/`（message id、NPCClient 解析代码、join 函数反汇编和静态库；
  GPLv3，含 LICENSE/ATTRIBUTIONS，仅作阅读参考，不链接进 vcmpbot）。
- **抓包**：`references/captures/`（`tcpdump -x` 文本；0.4.7.0 可用
  `references/scripts/parse_0470_pcap.py <capture> --server-port PORT` 解码 UDP 压缩层）。
- **参考客户端**：`references/clients/`（早期独立测试客户端源码；硬编码了当时路径，作为协议示例阅读）。
- **脚本**：`references/scripts/`
  - `parse_0470_pcap.py`：解析 0.4.7.0 抓包的 UDP 压缩层。
  - `verify_manifest.py`：按 manifest 校验下载目录（支持 size=null 以及 UTF-8/GBK 文件名）。
  - `gen_store.py`：生成 7 个文件的测试 store + manifest（7z 可选）。
- **真实下载样本**：`samples/`（只有 manifest 和日志，不含大体积 store 文件）。
- **项目文档快照**：`references/project_docs/`（AGENT.md、ENTRY.md、CHANGELOG.md）。

## 测试服务器说明

`test_servers/` 里包含四个版本的 VC:MP Linux x86_64 服务端二进制、server.cfg、7 个测试资源的 store
和 `resources_manifest.json`。端口和版本对应关系、启动/验证方式见 `test_servers/README.md`。
这些服务端没有加载游戏模式脚本或插件，只用于 store 下载测试。

## 验证状态

- 本目录的 `vcmpbot` 源码已单独执行 CMake 配置与构建，四个可执行文件均生成成功。
- 四个 `test_servers`（10112–10115）分别用构建产物做完整下载：每个 7/7 文件，SHA1/大小校验通过。
- 另外，0.4.7.0 的 40 文件 store 在原始工作区测试时 40/40 通过（未放入本导出）。

## 没有包含 / 已知限制

- 没有复制真实下载的完整 payload（`183.234.156.54_8189` 约 180 MiB、`114.66.10.206_8100` 约 119 MiB），
  只放了 manifest/日志/README 样本。想校验完整文件，可在原工作区用 `verify_manifest.py` 对
  `../downloads/<host>_<port>/manifest.json` 和 `store/` 运行。
- 没有复制原工作区的 `build/` 或 `.work/`；prebuilt 只提供 Linux x86_64。Windows 可以用同一份 CMake 重新构建。
- 0.4.7.0 仍然使用 VC:MP 0.4.7.0 原版 SLikeNet fork（为了保留 UDP 压缩层），
  其丢包可靠性没有像 SLikeNet master 那样做 1% 丢包验证；正常网络已验证。
- 04rel004/04rel006 的 JOIN 没有文件大小，`--manifest` 里 `size` 为 `null`，校验以 SHA1 为准。
- 没有覆盖 0.4.8、0.3.x 或更早版本。

## 样本校验（可选）

```bash
# 如果原工作区的真实 store 还在：
python3 references/scripts/verify_manifest.py \
  ../downloads/183.234.156.54_8189/manifest.json ../downloads/183.234.156.54_8189/store
python3 references/scripts/verify_manifest.py \
  ../downloads/114.66.10.206_8100/manifest.json ../downloads/114.66.10.206_8100/store
```
