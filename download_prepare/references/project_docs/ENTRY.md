# 项目：VC:MP 中文输入（客户端补丁 + 服务端兼容层）

> 目标：让 GTA Vice City Multiplayer（VC:MP 0.4）的玩家能用**中文输入法（IME）**在游戏里打字，并让中文**正确显示**、**正确传输**。
> 本文只写"现状与结论"，细节恢复上下文看 `AGENT.md`；改动看 `CHANGELOG.md`；会话纪要 `.agents/summary_<datetime>.md`。

## 1. 原始需求（保留原文）

1. 此项目仅让游戏支持中文输入，和中文输入法的接口，也就是 `Grand Theft Auto Vice City Multi Player`(`vcmp`)。
2. 技术栈：可以采用 `rust` 加速，但需要支持 `windows xp` 及以上；也可能只能用 `c`。
3. 支持：代理 `http://192.168.2.253:7890`、论坛 `forum.vc-mp.org`、`/develop/vcmp` 有研究资料。
4. 约束：研究资料放 `.work` 缓存。
5. 收尾：改动写 `CHANGELOG.md`；上下文写 `AGENT.md`；纪要写 `.agents/summary_<datetime>.md`。
6. 追加：代码变动要用 **git 提交**。

## 2. 结论：这件事必须四层一起改

| 层 | 位置 | 现状 | 结论 |
|---|---|---|---|
| ① 输入 | 客户端 `vcmp-game.dll` | 无 IME 接口，键盘可能走 DirectInput/扫描码 | **必须自己接管输入**（IMM32 + 可能自绘输入框） |
| ② 显示 | 客户端字体 | CP1252 位图字库，逐字节取字形 | **必须改渲染**（CJK 字形 + 双宽排版） |
| ③ 传输 | chat 包 | 字节串，服务端基本原样转发 | **全线 UTF-8**（发起人 2026-12-12 决定）；旧 GBK 只做**检测 + 兼容转换** |
| ④ 服务端 | exe（不可改）+ 插件/脚本 | 只能插件层介入 | 做**能力检测 + 兼容层 + 探针日志** |

### 2.1 默认情况下能渲染中文吗？**不能**

- 客户端字库是 CP1252 位图（VC:MP 开发者原话："the client uses the Windows-1252 codepage for the font bitmap"），GBK 中文字节被当成两个 Latin 字符画出来 → 乱码。
- 换行/长度按字节算，双宽字形即使画出来也会撑乱聊天框。
- 0.4.7 / 0.4.7.1 更新日志没有 unicode/UTF-8/字体改动；2024-08 有人在官方帖子下请求中文支持，无回应。
- 旁证：中文社区（MP-Gamer/CNInputManager）是用 3700 张 PNG 贴图拼聊天框来实现"中文输出"，且自述**不支持中文输入**。

### 2.2 现成的先例

- `ysc3839/vcmp-i18n`（2016）：**改名替换 `vcmp-game.dll`** + DirectWrite 自绘文字；只支持 04rel003 单个 build，**不支持 XP**，窗口 resize 崩溃（未处理 D3D device lost）。
- `bibiboxs/vcmp/CNInputManager`：服务端+client script 的 sprite 中文输出，无输入。
- `KewunGTA/re-vcmp`：宣称逆向 0.4.7.1，目前只有 README（源码逐步上传）；README 确认 VC:MP 用 **SLikeNet（RakNet 分支）**。

## 3. 已确认的关键事实

1. **客户端 = `vcmp.exe`（加载器）+ `vcmp-game.dll`（游戏侧）**。官方安装包只含浏览器 `VCMPBrowser.exe` + `SteamProxy`（都是 PE32 i386 / Subsystem 5.01），**不含** `vcmp-game.dll`。
2. **XP 兼容矩阵（实测导入表）**：
   - `0.4.7.0` / `0.4.7.1`：Subsystem **6.0** + 导入 `bcrypt!BCryptGenRandom` ⇒ **Vista+，跑不了 XP**
   - `04rel006`（2022，62A35348）：Subsystem **5.1**，无 bcrypt/WLDAP ⇒ 可以跑 XP
   - `04rel004`（2018，5B2D7C82）：Subsystem **5.1**，无 bcrypt/WLDAP ⇒ 可以跑 XP（`libpng15`）
   - 三个版本都导入 `IMM32!ImmAssociateContext`、GDI 文本、USER32 Raw Input，结构一致 → 补丁可以按 build 特征适配
3. **更新链路**：浏览器更新包在 `https://v04.vc-mp.org/Browser26.zip`（2026-09 版，PE32 i386 / Subsystem 6.00），它用 `POST http://u04.vc-mp.org/check` + `<build>.7z` 拉客户端；**u04.vc-mp.org 的 /check 现在 404**（直连/代理、GET/POST 都试过）。
4. **可用的下载源**：`http://u04.thijn.ovh/` 列出了全部 build 包（见 §4），这就是我们要的 `vcmp-game.dll` 来源。
5. **编码**：VC:MP 查询协议回包里的 servername/gamemode/map 是 GBK（历史遗留），但**本项目全线统一 UTF-8**：客户端内部、chat 包、服务端插件日志、脚本都用 UTF-8；只有识别到旧 GBK 数据时才做转换。服务端（v39 Linux）静态检查只看到昵称走 `mbstowcs` + "invalid nickname" 校验，chat 无明确 ASCII 过滤（**待实测**）。
6. **XP 构建约束**：当前 Rust 无 XP target（最低 `*-win7-windows-*`，tier 3）；XP 只能用 C/C++（MSVC v141_xp 或 MinGW/llvm-mingw i686 + subsystem 5.01）。
7. **启动方式可指定 DLL**：发起人的 launcher 用 `vcmp_core.exe --gta-exe ... --dll-file <versions/<ver>/vcmp-game.dll>` + `library_redirector.dll`。→ 补丁测试可以直接换 `versions/<ver>/vcmp-game.dll`，不动游戏目录。

### 3.1 `vcmp-game.dll`（0.4.7.1）静态体检结论（2026-12-12）

包 `build66B660F1.7z` 解出：`vcmp-game.dll`(4.47MB)、`vcmp-steam.dll`(同尺寸)、`bass.dll`、`libpng16.dll`、`sa_vehicle.txd`、`images/`、`version.txt`(=`66B660F1`)、`.appdata`(=`VCMP/04beta`)。

- **PE**：PE32 i386，6 节，**Subsystem 6.0**，无导出表（由 loader 按 DllMain 加载）。
- **关键导入**：
  - `IMM32.dll!ImmAssociateContext`（**只导入这一个 IME 函数**）
  - `USER32`：`RegisterRawInputDevices` / `GetRawInputData`、`GetKeyboardState` / `SetKeyboardState` / `GetAsyncKeyState`、`TranslateMessage`、`SetWindowLongA` / `CallWindowProcA`、`OpenClipboard` / `GetClipboardData` / `SetClipboardData`、`DrawTextA`、`PostMessageA`
  - `GDI32`：`CreateFontA` / `CreateFontIndirectA` / `AddFontMemResourceEx` / `ExtTextOutA` / `DrawTextA` / `CreateDIBSection` / `TextOutA`
  - **`bcrypt.dll!BCryptGenRandom`**（Vista+）→ **0.4.7.1/0.4.7.0 不可能在 XP 上跑**；XP 只能靠 04rel006/04rel004（待验证它们的导入表）。
  - `SLikeNet` RTTI（`RNS2_Windows@SLNet`）确认网络层是 SLikeNet。
- **输入**：客户端在初始化时执行 `ImmAssociateContext(hwnd, NULL)`（0x100f9bf6）**主动摘掉 IME**，随后 `SetWindowLongA(hwnd, GWL_WNDPROC, 0x10100ee0)` 安装自己的窗口过程。
- **WM_CHAR 是被处理的**：窗口过程把 `0x100~0x105` 映射到同一处理分支（0x10100f33），里面调 `0x1028ae00` 做输入事件分发。→ 只要能把字符送成 `WM_CHAR`，就有机会进到游戏自己的输入链路，**未必要逆向聊天缓冲区**。
- **文字渲染是 GDI 的**：`CreateFontA`+`DrawTextA`，并且有自定义字体系统：字符串 `[CUSTOMFONT] No Font files.` / `fonts/` / `Usage: /font <gap> <fontname>` / `con_fontname` / `tag_fontname`。
  → 中文显示可能**不需要**像 2016 年那样用 DirectWrite 重画：换一个带 CJK 的字体 + 让 ANSI 代码页/字符集走对，可能就能显示（在中文系统上 GBK 直接在 ANSI 路径上是能出字的）。**待实测确认**。
- **剪贴板可用**：聊天框很可能支持 Ctrl+V 粘贴（`GetClipboardData`/`SetClipboardText`），这是一个低成本验证/兜底通道。

## 4. 目标版本与包（用户要求支持的版本）

| 版本 | build id | 编译时间 | 包地址 |
|---|---|---|---|
| 0.4.7.1 | 66B660F1 | 2024-08-09 | `http://u04.thijn.ovh/files/build66B660F1.7z` |
| 0.4.7.0 | 66883FEA | 2024-07-05 | `http://u04.thijn.ovh/files/build66883FEA.7z` |
| 04rel006 | 62A35348 | 2022-06-10 | `http://u04.thijn.ovh/files/build62A35348.7z` |
| 04rel004 | 5B2D7C82 | 2018-06-23 | `http://u04.thijn.ovh/files/build5B2D7C82.7z` |

> 另外还有 04rel005/003/002/001/000/pb402/pb400 可下（04rel003 就是 vcmp-i18n 当年支持的那个 build 571C093D）。

## 5. 已定决策（来自发起人答复）

| 问题 | 结论 |
|---|---|
| 支持版本 | 0.4.7.0、0.4.7.1、04rel006、04rel004 |
| 最低系统 | **Windows XP**；更高系统可以用 Rust 做 |
| Steam 版 | 也要支持 |
| 编码 | **全部用 UTF-8**（发起人 2026-12-12 明确）。GBK 只作为“识别到旧数据时”的兼容分支 |
| 未装补丁的玩家 | 服务端做兼容层 |
| 范围 | **全部**文本（聊天、昵称、密码框、指令、名牌、控制台等） |
| 服务端 | 不能改 exe，但可以写插件 |
| IME | 需要支持**所有兼容性模式** |
| 测试机 | 发起人本机手动测试；我不需要拿到机器 |

## 6. 技术路线（当前方案）

- **客户端语言**：XP 版用 C（llvm-mingw i686 msvcrt，subsystem 5.01）；如果以后要 Win7+ 版本，可以另做 Rust 版。
- **注入点（候选，按优先级）**：
  1. 替换 `vcmp-game.dll` 并转发导出（先例可行；配合 launcher 的 `--dll-file` 测试最方便）；
  2. `d3d8.dll` 代理（不受客户端更新影响，天然拿到 D3D8 device 画字）；
  3. Steam 路径的 `vcmp-proxy.dll` / `vcmp-steam.dll`（待逆向确认）。
- **输入**：IMM32（`ImmAssociateContext` / `WM_IME_*` / `ImmSetCompositionWindow`）；若客户端不走 `WM_CHAR`，则自绘输入框并直接调内部发送函数。
- **显示**：GDI/FreeType 生成字形 → 缓存到 D3D8 贴图；处理双宽、换行、`#RRGGBB` 颜色码、device lost、聊天滚动。
- **服务端**：Squirrel/插件 hex 探针（验证 chat 原样转发、长度上限、昵称校验），再做"客户端能力检测 + 中文/降级分流"。

## 7. 缺什么 / 当前阻塞

1. ~~客户端二进制~~：**0.4.7.1 已拿到**（`http://u04.thijn.ovh/files/build66B660F1.7z` → `.work/client/versions/0.4.7.1/vcmp-game.dll`）。0.4.7.0 / 04rel006 / 04rel004 的包正在下（网速很慢，~30KB/s）。
2. **x86 工具链**：llvm-mingw 从 GitHub 下载超时（太慢），改用 Ubuntu 源里的 `gcc-mingw-w64-i686`（debs 已下，正在解包到 `.work/mingw`）。
3. **反汇编/调试**：本机没有 IDA/Ghidra/x64dbg（静态分析可以用 objdump + 自己写脚本，动态调试只能靠发起人）。
4. **服务端实测**：需要一次"补丁客户端发中文 → 服务端日志"的联调。
5. **vcmp.txit.top 镜像**：按 launcher 源码的格式（`POST /download`，multipart 字段 `json={"version","password"}`）试了，返回 500/404；怀疑需要 `password` 或后端坏了。

## 8. 下一个里程碑

1. 解包拿到 4 个版本的 `vcmp-game.dll`，出 PE 体检报告（导入表/导出/构建号/字符串）。
2. 定位：聊天输入处理、文字绘制函数、chat 发送函数。
3. 写一个"只加载 + 写日志"的代理 DLL，让发起人在 XP 和 Win10 上各跑一遍，确认注入链路。
4. 服务端起服 + hex 探针插件，实测中文 chat 的收/发/长度。
5. 再进入 IME 输入与 CJK 渲染。

## 9. 测试服（一直在跑）

- 地址：**`192.168.2.9:8192`**（和你的代理同网段；浏览器里 Add Server 直接填这个）
- 服务端：VC:MP 0.4.7.1 Linux v39（`-allow-server-runas-root`，仅测试用），配置在 `.work/tserver/`
- 插件：`server/probe/plugin.c` → `.work/tserver/plugins/chatprobe.so`（API 2.0，注意 v39 声明的是 2.0）
### 9.1 多版本测试服（2026-12-18 起，端口 10000–10003）

| 端口 | 客户端版本 | 服务端 build | 目录 |
|---|---|---|---|
| 10000 | 04rel004 | v23 | `.work/svrs2/rel004` |
| 10001 | 04rel006 | v34 | `.work/svrs2/rel006` |
| 10002 | 0.4.7.0 | v38 | `.work/svrs2/v470` |
| 10003 | 0.4.7.1 | v39 | `.work/svrs2/v471` |

- 地址均为 `192.168.2.9:<port>`，每个实例都加载 `chatlog.so`（聊天/指令 hex + UTF-8 校验 + 日志）和 `chatprobe.so`（出生时发 4 行 UTF-8/GBK/ASCII 测试文本）
- 服务端旧 build 下载地址：`https://v04.thijn.ovh/server/VCMP04_server_v<N>_linux64.zip`（v35–v38 在该主机上是 HTML 页面，需改用 `https://v04.vc-mp.org/server/...`）；v15–v16=04rel003，v17–v23=04rel004，v30–v34=04rel006，v38=0.4.7.0，v39=0.4.7.1
- 旧服务端也能加载我们 API 2.0 的插件（声明 minor=0）

- 插件做的事：
  1. 玩家出生时发 4 行测试文本：**UTF-8 短句 / UTF-8 长句 / GBK 对照 / ASCII 对照**
  2. 每条聊天记录到 `.work/tserver/chatprobe.log`：player id、字节长度、**hex**、`utf8_valid`、原始字节
  3. 记录 `OnPlayerBeginTyping` / `OnPlayerEndTyping`（判断 IME 场景下客户端有没有进入 typing 状态）
- 自检：本机用 `.work/query.py` 走 VCMP 查询协议，能拿到 `0.4.7.1 / CN Input Test`

## 10. 阶段 0 待办（等发起人实测）

1. 把 `client/out/d3d8.dll` 放进 GTA VC 目录，进测试服，按 T 打中文，回传 `%TEMP%\vcmpcn.log`。
2. 看测试服上那 4 行里 **UTF-8 那两行**能不能正常显示（这决定显示层要不要重写）。
3. 如果显示正常：补丁只需要“IME → UTF-8 字节 → 聊天输入”。

### 9.2 发起人首轮进服记录（2026-12-18）

四个服都连上了（玩家名 `2b2ttianxiu`）：10000/10001/10002 有 `OnPlayerSpawn`，10003 没有 spawn；四个服都出现 `OnPlayerBeginTyping` 后 `OnPlayerDisconnect reason=1`，**没有任何 `OnPlayerMessage` / `OnPlayerCommand`** —— 即聊天内容没有真正发出去（可能没按回车，或客户端没发）。
→ 待确认：老版本（04rel004/04rel006/0.4.7.0）上出生那 4 行测试文本的显示情况；以及为什么没发出 chat。

### 9.3 探针 v3（安全模式）

`client/out/d3d8.dll` + `client/vcmpcn.ini`（放在 DLL 旁边）：
`ime=1`（挂回 IME + 记 WM_IME/WM_CHAR）、`hook_draw=1`（只记录 DrawTextA/TextOutA/ExtTextOutA，不改行为）、`force_font=0`（默认不强制替换字体，v2 崩溃疑似就是强制 SimSun + GB2312 引起）。
要验证字体只需把 `force_font=1` 单独打开。


## 11. 假客户端 + 资源下载器（2026-12-18）

需求：写一个**资源下载器**（把服务器 store 资源拉到本地，方便加速/缓存），以及一个**假人**进服监听聊天和 stream（部分服务器的 chat 通过 stream 下发）。

产出：`tools/vcmpbot/`（C++17）。四个构建：`vcmpbot`（0.4.7.1，协议 47 + VC:MP 消息 ID 顺序）、`vcmpbot_0470`（0.4.7.0，`third_party/slikenet_0470` 的原版 fork + UDP 压缩层）、`vcmpbot_old`（04rel004，协议 6 + 标准消息 ID 顺序，通过 `protocol_old/include` 覆盖头文件）、`vcmpbot_rel006`（04rel006，协议 6，客户端包 ID 不同）

- `listen`：进服并监听
  - 聊天 `0x6A`（服务端 SendClientMessage）、玩家文本 `0x6C`（尽力解码）
  - 服务端脚本数据 stream `0x6E`（服务端 SendClientScriptData / 客户端 OnClientScriptData），打印长度/文本/hex，`--save-streams` 原样存 `.bin`
  - `--jsonl`、`--log`、`--duration`、`--reconnect`；`--spawn` 可选（选 class 0 → 请求出生 → 发 SPAWN）
- `download`：读取 JOIN 中 store 清单（SHA1/大小/storeurl），与本地文件 SHA1 对比后，经客户端 0x58 请求缺的文件，由 SLikeNet `FileListTransfer` 收全 → 校验大小与 SHA1 → 写 `.part` 后重命名
  - `--only` glob、`--force`、`--list-files`、`--manifest`、`--timeout`；每批最多 255 个文件
- 已实测（本地）：
  - 0.4.7.1 服务器 8192/10003 可进服并监听聊天
  - `.work/botstore` 测试服（端口 10010，store 含 a.txt、sub/b.txt、big.bin 307200 字节，并加载 streamprobe 插件）下载全部文件成功且 SHA1 一致；重复运行会跳过；`--force --only 'sub/*'` 只重下匹配项
  - `--spawn` 在 8192 上成功出生并收到 chatprobe 的 4 条 UTF-8/GBK/ASCII 测试聊天
- 协议结论详见 `AGENT.md` §10 与 `tools/vcmpbot/README.md`
- 当前支持 0.4.7.0 / 0.4.7.1 / 04rel004 / 04rel006；0.4.8、0.3.x 未支持
- 04rel004 老协议（2026-12-18）：0x98 加入包、JOIN 0xAF（无压缩、无文件大小）、store 0xB8；最终校验会按 SHA1 去重补齐同名内容文件（[dup]）
- 04rel006（2026-12-18）：加入包版本 67400、91 字节固定块；store 请求 0xB9；REQUEST_CLASS/REQUEST_SPAWN/SPAWN = 0xA5/0xA6/0xA7；本地资源服 10013 的 7 个文件完整下载并校验通过
- 0.4.7.0（2026-12-18）：传输 protocol 47 + 收到 reply2 后双向 UDP 位移 zlib 压缩层（`third_party/slikenet_0470`）；加入包 0x35 老式头（版本 67700，91 字节块）；JOIN 0x4C 不压缩（u16 文件数）；store 0x5B。本地资源服 10012（7 文件）与 10017（40 文件）完整下载并 SHA1 校验通过
- 真实下载产物 2：`downloads/114.66.10.206_8100/store/`（04rel004 服务器“极限竞速 Extreme Racing”，217 文件、124,989,058 字节，全部 SHA1 与 JOIN 清单一致；213 个传输 + 4 个同 SHA1 补齐）
- 资源测试服（2026-12-18 启动并在会话期间运行）：0.4.7.0 在 10012（`.work/svrs3/v470/store`，7 文件）和 10017（`.work/svrs3/v470_big/store`，40 文件）；04rel006 在 10013（`.work/svrs3/rel006/store`，7 文件）。生成脚本 `.work/gen_store_resources.py`。前一次连接异常退出后同名重连会被 ghost 会话挡住，换名或等几秒即可
- 丢包损坏修复（2026-12-18）：旧内嵌 SLikeNet fork 在 UDP 丢包时会让大文件内容损坏（大小对、SHA1 错、重下每次不同）；已换成 SLikeNet master。1% 丢包代理与真实服务器都校验通过
- 真实下载产物：`downloads/183.234.156.54_8189/store/`（111 文件、188734191 字节，全部 SHA1/size 与 JOIN 清单一致），详见该目录 `README.txt` 与 `manifest.json`
- 使用的协议研究源码：`.work/repos/npc-vcmp`（habi498/NPC-VCMP，含 NPC 假客户端协议常量与旧 SLikeNet fork）
