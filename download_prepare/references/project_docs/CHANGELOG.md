# CHANGELOG

## 2026-12-18 — feat(vcmpbot)：补齐 0.4.7.0 与 04rel006，四版本可下载

- 新增 `vcmpbot_0470` 与 `vcmpbot_rel006`，加上原有 `vcmpbot`/`vcmpbot_old`，一次构建产出四个版本。
- 0.4.7.0：引入 `third_party/slikenet_0470`（VC:MP 0.4.7.0 原版 SLikeNet fork + UDP 位移 zlib 压缩层）；修复接收解压前源地址被清零的问题（根因是 `sockaddr_in` 端口被解压路径破坏），补上异常包不退出、每包释放、压缩包头判定。
- 0.4.7.0 应用层：加入包 0x35 老式头（`03 0d c5 32` + 版本 67700 + 91 字节块）；JOIN 0x4C 的清单不压缩（u16 文件数 + SHA1/大小/名字 + padding bit）；store 0x5B 与 0.4.7.1 相同；聊天/stream/出生 ID 全部按 0.4.7.0。
- 04rel006：加入包版本 67400、91 字节固定块，store 请求 0xB9，REQUEST_CLASS/REQUEST_SPAWN/SPAWN = 0xA5/0xA6/0xA7；JOIN 格式与 04rel004 相同。
- 资源测试服：0.4.7.0 在 10012（7 文件）与 10017（40 文件），04rel006 在 10013（7 文件）；新二进制对三个 store 全部下载并通过 SHA1 校验（7/7、40/40、7/7）。
- 文档更新：`tools/vcmpbot/README.md`、`third_party/README.md`、`AGENT.md` §10.2.3、`ENTRY.md` §11、会话纪要。

## 2026-12-18 — feat(vcmpbot)：支持 04rel004 老协议，下载并校验 114.66.10.206:8100

- 新增 `vcmpbot_old` 构建：SLikeNet protocol 6 + 标准消息 ID 顺序（`protocol_old/include` 覆盖 `version.h`/`MessageIdentifiers.h`），共用同一份 SLikeNet master 源码。
- 还原并实现 04rel004 应用层：0x98 加入包（9 字节头 + 名字 + 零 bit + 83 字节固定块）、JOIN 0xAF（无压缩、无 size）、store 0xB8、聊天 0xCB/文本 0xCD/stream 0xCF、出生 ID。
- 老 RakNet 4.082 服务端与 SLikeNet master 的 FileListTransfer 互通验证通过。
- 最终校验阶段增加同 SHA1 去重补齐：服务端按 SHA1 只发一份时，用本地已校验的同内容文件补齐其余文件名（日志 `[dup]`），避免漏文件。
- 实测 114.66.10.206:8100（极限竞速 Extreme Racing）：217/217 文件、124,989,058 字节，全部 SHA1 与 JOIN 清单一致；213 个服务端传输 + 4 个同 SHA1 补齐。产物在 `downloads/114.66.10.206_8100/`。
- 文档：更新 `tools/vcmpbot/README.md`、`AGENT.md` §10.2.2、`ENTRY.md` §11、`CHANGELOG.md` 与会话纪要。

## 2026-12-18 — fix(vcmpbot)：修复丢包下资源下载损坏，完整校验 183.234.156.54:8189

- 复现：旧内嵌 SLikeNet fork 经 1% 丢包 UDP 代理（.work/lossy_proxy.py）下载 drift_unp.7z / mj_unp.7z 时，文件大小正确但 SHA1 不匹配且重下内容变化；直连 localhost 正常
- 原因：旧 fork 的可靠性层/分片重组在丢包重传下会损坏数据；SLikeNet master 已修复
- 修复：third_party/slikenet 换成 SLikeNet master 源码（保留 VC:MP MessageIdentifiers 顺序与协议号 47；构建排除 crypto），移除 VCMP_0470 实验构建及 0.4.7.0 专用源码
- 验证：
  - 1% 丢包代理下重下 drift_unp.7z（4,729,934B）与 mj_unp.7z（11,992,992B）SHA1 通过
  - 真实服务器 183.234.156.54:8189 重新完整下载 111/111 文件，188,734,191 字节，全部 size+SHA1 与 JOIN 清单一致（独立 Python 校验通过），0 错误
  - 聊天/stream/spawn 在新版 SLikeNet 下回归通过（10010 streamprobe、8192 chatprobe）
- 产物：downloads/183.234.156.54_8189/store/（全部由 vcmpbot 下载，无人工拷贝）；manifest.json、download.log、events.jsonl、README.txt
- 文档：更新 tools/vcmpbot/README.md、tools/vcmpbot/third_party/README.md、AGENT.md §10.2.1、ENTRY.md §11

## 2026-12-18 — vcmpbot：假客户端（聊天/stream 监听）+ 服务器资源下载器

- 新增 `tools/vcmpbot/`（CMake 3.10+，C++17，内嵌 SLikeNet 0.1.3 VC:MP fork）：
  - `listen`：0x35 加入协议 + 监听聊天 0x6A / 玩家文本 0x6C / 服务端脚本数据 stream 0x6E；支持 `--save-streams`、`--jsonl`、`--log`、`--spawn`、`--reconnect`
  - `download`：解析 JOIN 0x4B 的 zlib 压缩 store 清单（SHA1/大小/storeurl），按本地 SHA1 去重，发 0x58 请求后经 SLikeNet FileListTransfer 接收、校验并原子落盘；支持 `--only`、`--force`、`--list-files`、`--manifest`、`--timeout`
- 协议研究（本地 v39 in-process 实测 + 抓包）：
  - 连接密码必须包含结尾 NUL；SLikeNet 消息 ID 使用 VC:MP 重排顺序（accepted=0x16）
  - 还原 0x35 加入包（版本位域 + StringCompressor）与 0x4B JOIN 压缩格式
  - 还原 0x58 store 请求与 FileListTransfer 下载；server 带 storeurl 时仍走 RakNet 下发
  - stream 包 0x6E 格式为 u32be 长度 + 数据（SendClientScriptData）
  - 0.4.7.0 的包 ID 偏移与 UDP 层 zlib 压缩已记录，并补了 Linux 发送压缩（实验，未打通握手）
- 验证：
  - 0.4.7.1 服务器 8192/10003 成功进服监听；`--spawn` 收到出生后的 4 条测试聊天
  - 10010 测试服下载 a.txt / sub/b.txt / 307200 字节 big.bin，SHA1 全部一致；重复运行跳过；`--force --only` 生效
  - JSONL 事件可被 Python json 解析
- 文档：`tools/vcmpbot/README.md`、`tools/vcmpbot/third_party/README.md`；更新 `ENTRY.md`、`AGENT.md`

## 2026-12-12 — 项目立项：需求梳理与可行性调研（无代码改动）

- 读取 `ENTRY.md`，明确目标：让 VC:MP 支持中文输入（IME）与中文显示。
- 调研结论（详见 `AGENT.md` §1）：
  - 客户端由 `vcmp.exe` + `vcmp-game.dll` 组成；官方安装包只含浏览器（`VCMPBrowser.exe` + `SteamProxy`，均为 PE32 i386 / Subsystem 5.01），游戏 DLL 由更新服下发。
  - 官方仅有位图拉丁字库，无 Unicode/IME 支持；历史先例 `vcmp-i18n`（2016）用改名替换 `vcmp-game.dll` + DirectWrite 自绘，只支持单版本且不支持 XP。
  - `CNInputManager` 只解决"中文输出"（sprite 拼字），README 自述不支持中文输入。
  - 服务端（Linux v39）静态检查：无 `isprint`/`iconv`；有 `mbstowcs` 与 "invalid nickname" 校验（中文昵称可能被拒），chat 转发行为待实测。
  - 当前 Rust 无 XP target（最低 `*-win7-windows-*`），XP 只能 C/C++。
- 本机新增调研缓存（`.work/`，可删）：
  - `.work/client/`：安装包、MSI、解出的浏览器 PE 与 OLE 流
  - `.work/msix.py`、`.work/cabx.py`：MSI/CFB 与 CAB/MSZIP 解析脚本
  - `.work/server/`：v39 Linux 服务端
- 未改动任何源码；阻塞项与待确认问题见 `AGENT.md` §4/§5。
