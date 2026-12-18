# AGENT.md — VC:MP 中文输入支持（客户端补丁 + 服务端配合）

> 本文件用于快速恢复上下文。每次会话结束前更新；改动记录写 `CHANGELOG.md`，会话纪要写 `.agents/summary_<datetime>.md`。

## 0. 目标与边界

**目标**：让 GTA Vice City Multiplayer（VC:MP 0.4）的玩家能在游戏内用中文输入法（IME）打字，并让中文正常显示给其他人。

拆开就是 4 层，缺一层就不成立：

| 层 | 位置 | 现状 |
|---|---|---|
| ① 输入 | 客户端 `vcmp-game.dll`（外部 IME 只在这里生效） | **不存在任何官方接口，必须自己做客户端补丁** |
| ② 显示 | 客户端字体渲染（VC:MP 自己用位图字库） | 只有拉丁/CP1252 字形；中文需要自绘或换字库 |
| ③ 传输 | 客户端 ↔ 服务端 chat 包（字节串） | 需要实测：服务端是否原样转发非 ASCII 字节 |
| ④ 服务端 | 服务端 exe + Squirrel/插件层 | 需要判断"能不能发中文"、按客户端能力放行 |

**不在范围内（除非另行确认）**：服务器脚本内容汉化、服务端 `Message()` 的中文输出方案（已有人用 sprite 方案做过，见 §1）。

## 1. 已确认的事实（2026-12-12 调研）

1. **VC:MP 客户端结构**：`vcmp.exe`（加载器/浏览器入口）+ `vcmp-game.dll`（真正的游戏侧模块）。
   - 官方安装包装的其实只有浏览器：解压 `VCMP04_Installer.10.zip` → 内含 `VCMP_Installer.msi` → MSI 里的 cab 只有 `VCMPBrowser.exe`(738KB)、`SteamProxy`(8.7KB) 和一个自定义动作 DLL；**游戏本体 DLL 由浏览器从更新服下载**。
   - 浏览器字符串里有：`%s\vcmp-game.dll`、`%s\version.txt`、`%s.7z`、`%s/download`、`%s/check`、`http://u04.vc-mp.org`、`http://master.vc-mp.org`、`vcmp-proxy.dll`、`vcmp-steam.dll`。
   - `VCMPBrowser.exe` / `SteamProxy` 都是 **PE32 i386，Subsystem 5.01（XP 时代）**。
   - 探测 `http://u04.vc-mp.org/{check,version.txt,<ver>.7z}` 均 404，**更新路径还没还原出来**（需要在 Windows 上跑浏览器抓包，或逆向 VCMPBrowser）。
2. **客户端只有位图拉丁字库**：VC:MP 开发者 Stormeus 明确说过字体是"把所有拉丁字符做成一张位图贴图"，并且反对全 Unicode（内存/DoS 问题）。原帖：<https://forum.vc-mp.org/index.php?topic=2147.0>
3. **历史先例**：ysc3839 2016 年的 `vcmp-i18n`，做法是**改名替换 `vcmp-game.dll`**（原 DLL 改成 `vcmp-game1.dll`），用 DirectWrite 自绘文字。
   - 只支持 04rel003 单个构建、**不支持 XP**、窗口 resize 会崩（没处理 D3D device lost），源码在 bitbucket 已基本不可达。
4. **"中文输出"已有成熟土办法（但不是输入）**：MP-Gamer 的 `CNInputManager` 用 3700+ 张 PNG 字形 + client script sprite 拼出聊天框；README 明确写"目前版本暂不支持中文输入"。仓库：<https://github.com/bibiboxs/vcmp/tree/master/CNInputManager>
5. **VC:MP 官方立场**：对 DLL 注入/加载其它文件"不欢迎"（论坛回帖），没有官方 Unicode/IME 支持计划。→ 分发方式有社区风险，需要提前决策。
6. **服务端二进制（Linux v39）静态检查**：
   - 没有 `isprint`/`iconv` 之类调用；有 `mbstowcs`/`wcslcat` 和字符串 `Kicking connecting player at ID %d, invalid nickname.` → **昵称有宽字符校验**，中文昵称很可能被判 invalid（待实测）。
   - 没找到明确的 chat 过滤函数；**chat 是否原样转发非 ASCII 字节仍未验证**。
7. **Rust 与 XP**：当前 rustc 1.101 的 Windows target 最低是 `*-win7-windows-*`（tier 3，需 build-std），**没有任何 XP target**。所以"支持 XP"基本等于 C/C++（MSVC v141_xp 或 MinGW i686）。

## 2. 技术路线（待拍板）

### 2.1 注入点（三个候选）
| 方案 | 做法 | 优缺点 |
|---|---|---|
| A. 替换 `vcmp-game.dll` | 原 DLL 改名，自己的 DLL 用同名并转发导出 | 2016 年验证过；但客户端每次更新都可能破坏，且要处理导出转发 |
| B. 代理 `d3d8.dll` / `dinput8.dll` | 在游戏目录放同名代理 DLL | 游戏本体加载早、不需要客户端配合；VC:MP 更新不影响；D3D8 代理天然拿到 device，方便画字 |
| C. 外挂注入器 | 单独 exe + CreateRemoteThread | 用户体验差、更像外挂，社区风险最高 |

**倾向 B（d3d8 代理）+ 备用 A**。注意 Steam 版还有 `vcmp-proxy.dll`/`vcmp-steam.dll` 这条线要确认。

### 2.2 输入
- 用 IMM32：`ImmAssociateContext` / `ImmGetContext` / `ImmSetCompositionWindow`，处理 `WM_IME_STARTCOMPOSITION / COMPOSITION / RESULT / ENDCOMPOSITION`、`WM_IME_SETCONTEXT`（不吞候选窗）。
- 关键未知：VC:MP 的聊天输入是不是走 `WM_CHAR`。如果它只读 `GetKeyboardState`/DirectInput 扫描码，就必须走"自己接管输入"，也就是：
  - 进入聊天时挂我们自己的窗口/输入框（画在聊天框位置），自己收键和 IME；
  - 组好字节串后**直接调用客户端内部的 chat 发送函数**（需要逆向定位），而不是往原输入缓冲里塞。
- 现代表情/标点/全角符号、多行、候选窗定位都要覆盖。

### 2.3 显示
- 需要 CJK 字形：GDI `DrawText`/GDI+ 画到 DIB 再上传贴图（XP 可用），或 FreeType + 自建字形缓存（性能好，工作量大）。
- 必须处理：双宽字符、聊天换行/滚动、`#RRGGBB` 颜色码、聊天框淡出、D3D device lost/reset 后的重建。
- 文字绘制钩子：hook `CFont::PrintString`（GTA VC 内部）或 VC:MP 自己的绘制函数；用 d3d8 代理的 EndScene 做 overlay 也行。

### 2.4 编码与协议（关键决策）
- 线上字节：GBK(CP936) 还是 UTF-8？
  - GBK：跟现有中文服脚本（ANSI/GBK）一致；2 字节/字；对非中文语言不友好。
  - UTF-8：通用，但 3 字节/字，聊天长度上限按字节算会砍掉一半字数；现有脚本会乱码。
- 需要先确认 VC:MP 聊天长度限制（按字节还是按字符）以及服务端是否会截断。
- 非补丁客户端收到中文 = 乱码（CP1252 字形）。要么"全服强制装补丁"，要么服务端提供能力检测/降级（拼音、英文、或 sprite 方案）。

## 3. 需要的东西（checklist）

**资产**
- [ ] `vcmp-game.dll`（0.4.7.x，x86 32-bit）+ 对应 `vcmp.exe`；记录文件 hash/构建号
- [ ] GTA Vice City 1.0（美版）游戏目录（本机没有，且是版权物）
- [ ] （若要支持 Steam 版）Steam 版 `gta-vc.exe` + `vcmp-proxy.dll`/`vcmp-steam.dll`
- [ ] 目标服务端 exe（Linux v39 已有；Windows 版有 v39 win32/win64）

**环境**
- [ ] 一台 Windows（XP 一台、7/10 一台）或 VM，装好 GTA VC + VC:MP，能跑 IME
- [ ] x86 调试/逆向：x64dbg、IDA/Ghidra（本机都没有）
- [ ] 交叉编译：i686 MinGW-w64（本机没有）或 Windows 上的 MSVC v141_xp
- [ ] 中文输入法测试矩阵：微软拼音、搜狗、QQ、Rime/windinput（新版部分只走 TSF，需验证 IMM32 兼容模式）

**结论/决策**
- [ ] 目标客户端版本 & 是否要求"抗更新"
- [ ] 编码（GBK / UTF-8）
- [ ] 兼容策略（是否允许非补丁客户端进服）
- [ ] XP 是否硬性要求
- [ ] 分发形态与合规（社区立场、许可证）

## 4. 缺的东西（当前阻塞）

1. **没有客户端二进制** → 无法确认 IMM32/DirectInput/WM_CHAR 的实际行为，也无法定位 chat 发送函数和绘制函数。
   （2026-12-12 第二轮：安装包确认不含客户端 DLL，官方更新服 `/check` 从本机/代理都 404，见 §7。**需要发起人从已装好的客户端目录里拿 `vcmp-game.dll`**。）
2. **没有 Windows + GTA VC** → 无法跑 IME，无法抓更新包，无法动态调试。
3. **服务端"能不能发中文"还没实测** → 静态只能看到昵称校验；chat 需要真实客户端发包才能验证。
4. **没有 x86 工具链**（MinGW/MSVC）和 **x86 反汇编环境**（x64dbg/Ghidra）。
5. **没有版本指纹**（客户端/服务端 build hash），补丁没法做特征码匹配。

## 5. 开放问题（等发起人回答）

见会话中的提问列表；回答后把结论写进 §2/§4 并更新 `CHANGELOG.md`。

## 6. 下一步（按依赖排序）

1. 拿到 `vcmp-game.dll`（你在 Windows 上装一次客户端，或在浏览器更新后从安装目录拷出来给我；只要 DLL，不要游戏资源）。
2. 静态体检：PE 导入表（DInput8/D3D8/IMM32/User32）、字符串、导出、构建号；确认 chat 输入与绘制的大致位置。
3. 服务端联调：Linux v39 起服 + 你那边客户端发一条含中文的 chat，插件打 hex 日志，看服务端是否原样转发。
4. 定编码与降级策略，再动客户端代码。

## 7. 第二轮补充（2026-12-12 下午）

### 7.1 新浏览器与更新服
- 论坛 2026-09-05 的浏览器更新指向 `https://v04.vc-mp.org/Browser26.zip`（内含 `Browser.exe`，PE32 i386 / Subsystem 6.00）。
- 新浏览器里的更新逻辑和 2018 版一致：`POST http://u04.vc-mp.org/check`（JSON body，带 `Content-Type: application/json`）、`%s.7z`（包名是 12 位 hex：`%08x%04x%04x`）、`<version>/download`、`<version>/vcmp-game.dll`、`<version>/version.txt`。
- **实测**：`http://u04.vc-mp.org/check` 无论 GET/POST、直连/走代理、各种 JSON body，全部 404（Cloudflare 边缘，0 字节）；`/check/`、`/api/check` 等变体也 404。`v04` 只放固定文件名（`VCMP04_Installer.10.zip`、`Browser26.zip`），猜 `VCMP04_Client.7z` 之类全是 404。
- 结论：**更新接口现在拿不到数据**（可能改了路由/仅对官方客户端开放），所以客户端 DLL 只能从已安装目录拷贝。

### 7.2 相关逆向资料
- `KewunGTA/re-vcmp`：号称逆向 VC:MP 0.4.7.1 客户端+服务端，但仓库目前只有 README（"源码会逐步上传"）。README 里有两条有用信息：VC:MP 用 **SLikeNet（RakNet 分支）**；作者另有 `imgui-dx8-impl`（DX8 的 ImGui 渲染器，可考虑复用做聊天 UI/候选词）。
- 由于是 SLikeNet，将来可以用假客户端（RakNet + RPC）在 Linux 上直接测服务端 chat 收发，不必等 Windows。

### 7.3 默认渲染
- 0.4.7 / 0.4.7.1 更新日志**没有任何 unicode/UTF-8/字体**改动；2024-08 有人在 0.4.7.1 帖下请求 UTF-8/中文，官方没回应。
- 客户端字体是 CP1252 位图字库，逐字节取字形 → GBK 中文的 2 个字节会被画成两个 CP1252 字形（乱码），且换行/长度按字节算。
- **所以默认不能渲染中文**：显示层也必须改（自绘 CJK 或换字库），这与输入层是两件独立的事。

### 7.4 镜像接口 vcmp.txit.top（来自发起人自己的 launcher 源码）

从 `tianxiu2b2t/vcmp_launcher_v2`（`crates/launcher_core/src/resource.rs`）还原出接口：

```
POST https://vcmp.txit.top/download/          # reqwest 里是 join("download/")
multipart/form-data，字段 json = {"version":"<ver>","password":"<pw>"}
响应 = 7z 包（内含 version.txt 与 vcmp-game.dll 等）
```

- 实测：`/download`（无斜杠）带 json → 500 `{"$isServiceError":true,...}`；`/download/` → 404。各种 version（0.4.7.1 / 04rel006 / 0.4.7.0 / 04rel004）+ 空密码结果一致。**怀疑需要 `password`，或后端上游（u04）本身就是坏的**，待发起人确认。
- 同仓库给出：`MIRROR_UPDATE_URLS = https://vcmp.txit.top`、`UPDATE_URLS = u04.vc-mp.org / u04.thijn.ovh / u04.adtec.ovh`（后两个还没试）。
- **客户端查询协议**（`server.rs`，可直接复用）：UDP 发 `"VCMP" + ip(BE u32) + port(BE u16) + 'i'` 和 `+'c'`，回包里 version 是 12 字节 ASCII（如 `04rel006`），servername/gamemode/map 是 **GBK**。→ 印证线上文本编码 = GBK。
- 发起人的 launcher 用 `vcmp_core.exe --gta-exe ... --dll-file <versions/<ver>/vcmp-game.dll>` + `library_redirector.dll`，说明**版本的 vcmp-game.dll 可以在启动时指定**——补丁也可以走这条路。

### 7.5 0.4.7.1 客户端解剖（已下载并分析）

包来源 `http://u04.thijn.ovh/files/build66B660F1.7z`，解到 `.work/client/versions/0.4.7.1/`：

- 内容：`vcmp-game.dll`(4.47MB)、`vcmp-steam.dll`、`bass.dll`、`libpng16.dll`、`sa_vehicle.txd`、`images/`、`version.txt`(66B660F1)、`.appdata`(VCMP/04beta)
- PE：i386 / 6 节 / Subsystem 6.0 / **无导出表**；`bcrypt!BCryptGenRandom` ⇒ **0.4.7.x 不能跑 XP**
- 关键导入：`IMM32!ImmAssociateContext`(仅此一个)、Raw Input、`GetKeyboardState`、`TranslateMessage`、`SetWindowLongA/CallWindowProcA`、剪贴板、`DrawTextA`、GDI 字体(`CreateFontA/AddFontMemResourceEx`)
- 输入链路：0x100f9bf6 `ImmAssociateContext(hwnd,NULL)` **摘掉 IME** → 0x100f9c1c 装自己的 wndproc(0x10100ee0)；该 wndproc 把 0x100~0x105(含 **WM_CHAR**) 统一走 0x10100f33 → 0x1028ae00 分发
- 渲染链路：GDI 文本 + 自定义字体(`fonts/`、`/font <gap> <fontname>`、`[CUSTOMFONT]`) ⇒ 中文可能靠“换字体 + ANSI 代码页”就能出字，**待实测**

### 7.6 阶段 0 探针（已写，等发起人实测）

- `client/`：`src/probe.c` + `d3d8.def` + `Makefile`，产物 `client/out/d3d8.dll`
- 思路：d3d8 代理注入 → 轮询找游戏窗口 → 每隔 1s 检查并 `ImmAssociateContext` 挂回 IME → 子类化 wndproc 记录 `WM_IME_*`/`WM_CHAR` → 写 `%TEMP%\vcmpcn.log`
- 测试步骤见 `client/README.md`
- 工具链：`.work/mingw`（Ubuntu 的 gcc-mingw-w64-i686 13.2 + binutils 2.45 解包），`make` 即可出 i386 DLL

## 8. 本机 `.work` 现状

- `.work/client/VCMP04_Installer.10.zip`、`VCMP_Installer.msi`、`files/VCMPBrowser.exe`、`files/SteamProxy`、MSI 解出的 OLE 流（`msistreams/`）
- `.work/msix.py`（OLE/CFB 解析）、`.work/cabx.py`（CAB/MSZIP 解包）
- `.work/server/mpsvrrel32|64`（v39 Linux 服务端）
- 上游资料：`/develop/vcmp/vcmp_dev/.work/downloads`（各版本服务端）、`/develop/vcmp/vcmp_dev/.work/repos`（插件生态）

## 9. VC:MP 协议研究（RakNet / SLikeNet，2026-12-18）

目标：Rust 写一个"假客户端"（tools/vcmpbot），能连服务器 → 听聊天 → 下载服务器资源。

已确认（对本地 v39 服务端实测 + 读 SLikeNet 4.082 源码）：

- VC:MP 用 **SLikeNet**（RakNet 4.082 的 fork，源文件路径 `../shared/slikenet/`）。客户端 DLL 里的 MAGIC = `00ffff00fefefefefdfdfdfd12345678`。
- 服务端协议版本 `SLNET_PROTOCOL_VERSION` = **47 (0x2f)**（发错版本会收到 0x1b + 服务器版本）。源码下载在 `.work/raknet/`。
- **查询协议**（UDP，工作正常）：`"VCMP" + ip(BE u32) + port(BE u16) + 'i'`（或 `'c'`）；回包以 `"MP04"` 开头，后跟 version 字符串（如 `0.4.7.1`）+ 玩家数等。另有标准 RakNet unconnected ping（0x01 / 0x02 → 0x1c）。
- **离线握手**：
  1. `ID_OPEN_CONNECTION_REQUEST_1` = 0x05 + MAGIC(16) + version(1) + **零填充到 MTU（1400 字节）**（不填充服务器直接忽略！）
     → 回 `0x06`（28 字节：MAGIC + serverGUID(8) + hasSecurity(1) + MTU(2)=1428）
  2. `ID_OPEN_CONNECTION_REQUEST_2` = 0x07 + MAGIC + **地址（0x04 + ip4 + port2 BE）** + MTU(2) + clientGUID(8)
     → 回 `0x08`（35 字节）或 `0x12`（ID_IP_RECENTLY_CONNECTED，等几秒再试）
- **连接请求**（0x09）必须走**可靠性层**封装（离线报文发 0x09 永远无响应）：
  - 数据报头 = `0x80 | (isPacketPair<<4)...`（我们发 0x80）+ 3 字节 LE datagramNumber（`uint24_t`）
  - 内层包 = `(reliability<<5)`（RELIABLE=2 → 0x40）+ 2 字节 LE **位长度** + 3 字节 LE reliableMessageNumber + 数据
  - 数据 = `0x09 + clientGUID(8 LE) + Time(8 字节，__GET_TIME_64BIT 默认 1) + doSecurity(0)`（末尾剩余字节会被当成密码，密码长度必须为 0）
  - 服务端会 ACK 这个数据报（回 `c0 ...`），但**目前还没收到 0x10 ID_CONNECTION_REQUEST_ACCEPTED**——即服务端解析了数据报头但没把内层包交给上层。**下一步就是解决这一步**（怀疑是 congestionControl / 数据报序号或 fork 改动；需要继续对拍源码或抓真客户端包）。
- 资源下载机制（客户端字符串）：`FileListTransfer`（SLikeNet 文件列表传输，`CNetFileList`/`CServerFileList`）+ `CHttpDownloadOperator` / `CRakNetDownloadOperator`；服务端有 `storeurl` 配置和 `./store` 目录，客户端日志 `[FILES] Downloading files from base URL %s.`。
- 聊天监听（服务端侧）已完成：`server/chatlog/plugin.c` + `tools/chatwatch.py`（见 §7.4 附近）。


## 10. 假客户端与资源下载器（2026-12-18）

### 10.1 产物

`tools/vcmpbot/`（CMake + C++17）。SLikeNet master 在 `third_party/slikenet`（VC:MP 0.4.7.1 消息 ID 顺序 + 协议号 47，MIT/BSD；旧 fork 的丢包损坏见 §10.2.1）。04rel004/04rel006 用 `protocol_old/include` 覆盖为协议 6 + 标准消息 ID 顺序，复用同一份 master。0.4.7.0 单独用 `third_party/slikenet_0470`（VC:MP 0.4.7.0 原版 fork + UDP 压缩层）。README 在 `tools/vcmpbot/README.md`。

- 二进制：`tools/vcmpbot/build/vcmpbot`（0.4.7.1）、`vcmpbot_0470`（0.4.7.0）、`vcmpbot_old`（04rel004）、`vcmpbot_rel006`（04rel006）
- 子命令：`listen` / `download`；退出码 0 成功、1 连接/协议错、2 下载超时、64 参数错
- 协议 ID 常量在 `src/protocol.h`；join/编解码在 `src/join.cpp`、`src/text.cpp`；主逻辑在 `src/main.cpp`

### 10.2 已还原并实测的协议（0.4.7.1）

1. 底层 SLikeNet（协议号 47），且 MessageIdentifiers 顺序是 VC:MP 重排版：
   - `ID_CONNECTION_REQUEST_ACCEPTED=0x16`（不是上游 SLikeNet 的 0x10）
   - `ID_INVALID_PASSWORD=0x18`、`ID_INCOMPATIBLE_PROTOCOL_VERSION=0x1B`、`ID_FILE_LIST_TRANSFER_HEADER=0x1F`
   - 上游原版 MessageIdentifiers 直接用会收到 0x18/0x1B 等错位结果；内嵌的 master 已替换为 VC:MP 顺序。
2. RakPeer 密码：VC:MP 服务端把结尾 NUL 算进密码长度；`Connect(..., "\\0", 1)` 才能通过（空密码也必须带 NUL）。
3. 客户端加入（client→server 0x35，RELIABLE channel 0）：
   - u32be (net_ver>>1)，1 bit (net_ver&1)
   - u32be (build_ver>>1)，1 bit (build_ver&1)
   - StringCompressor::EncodeString(name)
   - 0xF0 字节，1 bit 1
   - StringCompressor 编码 `"0000000000000000000000000000000000000001"`，1 bit 1
   - StringCompressor 编码 `"0000000000000000000000000000000000000000"`
   - 0.4.7.1：net_ver=67710、build=0x66B660F1。0.4.7.0 的加入包是另一套格式，见 §10.2.3。
   - 加入包格式由 NPC-VCMP 的 npcConnect.a 反汇编 + 服务端交互还原；本工具自编的实现已被 0.4.7.1 服务器接受并正常 JOIN。
4. 服务端 JOIN（server→client 0x4B）：忽略 id 后 3 字节 → u8 player_id → float[4] 边界 → u8 hostlen+host → u8 namelen+name → **zlib 压缩块**（1 bit 0 + u32 src_len + 1 bit 0 + u32 comp_len + 数据，按位紧排）→ 解压后 u16 nFiles，每项 SHA1[20] + u32 size + u16 namelen + name + **1 个额外 bit**，最后 u8 has_storeurl（1 时 u16 len + url）。注意文件项是位对齐流，必须用 BitStream::Read 而不是 ReadAlignedBytes。
5. store 请求（client→server 0x58，RELIABLE_ORDERED channel 0）：u8 count + 两个 0 字节 + count×SHA1[20]；count=0 时额外写 u16 0（共 5 个 0）。服务端随后用 SLikeNet FileListTransfer（0x1F 等 ID）下发文件。即使 server.cfg 配置了 storeurl，本地 v39 服务器仍按这条路径推送文件。
6. 聊天（server→client 0x6A）：u8 id + RGB 3 字节 + 忽略 3 字节 + u16be 长度 + 文本。
7. 玩家文本（0x6C）：12 bit 长度 + 每字节按位压缩（参考 NPC-VCMP 的读法，属于尽力解码）。
8. 服务端脚本数据 stream（0x6E）：u8 id + u32be 长度 + 原始数据。服务端插件 API `SendClientScriptData` 即此包。

0.4.7.0 的包 ID 与传输差异见 §10.2.3（已支持）。

### 10.2.1 丢包导致的下载损坏（已修复）

- 现象：用旧的内嵌 SLikeNet（NPC-VCMP 的 0.1.3 fork 副本）下载真实服务器 183.234.156.54:8189 的大文件时，部分文件收到的大小正确但 SHA1 不一致，重下每次内容都可能不同（如 drift_unp.7z、mj_unp.7z）；直连本地服务器的同样文件一次通过。
- 复现：本地 v39 测试服（.work/storetest2，store 放 drift_unp.7z 4.7MB、mj_unp.7z 12MB），Python UDP 代理对双向各丢 1% 包（.work/lossy_proxy.py，监听 10012 → 10011）。旧客户端两个文件 0/2 校验通过（全部损坏）。
- 定位：旧 fork 的可靠性层/分片包重组在丢包重传后会损坏数据。SLikeNet master 对这部分做过重构（如 SplitPacketSort 等），换用 master 后（保留 VC:MP MessageIdentifiers 顺序、协议号 47）1% 丢包代理下 2/2 通过。
- 验证：真实服务器重新完整下载 111/111 文件（size+SHA1 对 JOIN 清单），输出在 downloads/183.234.156.54_8189/store/。
- 因此 third_party/slikenet 换成 SLikeNet master 源码；后来为支持 0.4.7.0，旧 fork 的 0470 文件重新放到 `third_party/slikenet_0470`（单独库/可执行文件），不影响 master 的 0.4.7.1/04rel004/04rel006。

### 10.2.2 04rel004 / 04rel006（老协议，protocol 6）

- 与 0.4.7.1 的区别：传输层用 SLikeNet protocol 6 + 标准 MessageIdentifiers 顺序（accepted=0x10）；构建时用 `protocol_old/include` 覆盖 `version.h` 与 `MessageIdentifiers.h`，其余 SLikeNet master 源码共用。
- 连接密码仍然要带结尾 NUL（`Connect(host, port, "\0", 1)` 可用）。
- 客户端加入 0x98：`u8 0x98` + 9 字节头（`03 0d c5 32 00` + 3 字节大端 ver（REL004=67000=0x0105B8）+ `u8` 名字长度）+ 名字 + 1 个零 bit + 83 字节固定块（`0x94` + 40×`0x18` + `0xCA` + 40×`0x0C` + `0x00`）。HIGH_PRIORITY、RELIABLE、channel 0。
  - 依据：npcclient/libs/x64/libnpc_static.a 的 `ConnectAsVCMPClient` 反汇编 + 用旧 RakNet 的参考客户端抓包核对。最初把块写成 44×0x18 / 36×0x0C 时服务端回 `0xB0 0x08` 后断开。
- 服务端 JOIN 0xAF：与 0.4.7.1 相同的头部（忽略 3 字节、u8 pid、4 个 float 边界、u8 hostlen+host、u8 namelen+name），然后未压缩 `u8 nFiles`；每项 `SHA1[20]` + `u8 namelen` + name（无 size、无 storeurl、无额外 bit）。
- 请求 store 0xB8：`u8 count` + 2 个零字节 + count 个 SHA1；空请求只写 3 个零字节（没有 0.4.7.1 的结尾 u16 0）。服务端用 FileListTransfer 发送；SLikeNet master 与老 RakNet 4.082 的 FileListTransfer 已验证互通。
- 聊天 0xCB / 玩家文本 0xCD / stream 0xCF；可选出生 ID 0xA4/0xA5/0xA6，SPECIAL_SIGNAL 0xB2，SPAWN_GRANTED 0xB6。
- 老服务器 store 的两个坑：JOIN 没有文件大小（manifest 的 size 为 null，校验只比 SHA1）；多个文件名可共用同一个 SHA1，服务端按 SHA1 去重只发一份。vcmpbot 的最终校验会遍历 selected 文件，用本地已通过 SHA1 的同内容文件补齐未收到的同名条目（日志 `[dup]`），并重新统计 verified/failed。
- 实测 114.66.10.206:8100（极限竞速 Extreme Racing）：217 文件、124,989,058 字节，全部 SHA1 与 JOIN 清单一致。213 个由服务端传输，4 个同名内容补齐（Weapon 13←Weapon 12、Tip Race/Tip Treasure Hunting←Tip Null、Weapon 1←Weapon 0）。输出 `downloads/114.66.10.206_8100/store/`。

- 04rel006：同一套 protocol 6 传输；加入包版本改为 67400、固定块 91 字节（83 字节后补 8 个 0x00）；store 请求用 0xB9；REQUEST_CLASS/REQUEST_SPAWN/SPAWN = 0xA5/0xA6/0xA7。JOIN 仍是 0xAF、u8 文件数、`SHA1[20]` + u8 名字长度 + name（无 size）。
- 04rel006 实测：本地资源服 10013 上 7 个文件，`vcmpbot_rel006` 与临时 SLikeNet 测试客户端都全部下载并 SHA1 匹配。
### 10.2.3 0.4.7.0（protocol 47 + UDP 压缩层）

- 传输：SLikeNet/RakNet protocol 47 + VC:MP 消息 ID 顺序；使用 `third_party/slikenet_0470`（VC:MP 0.4.7.0 原版 SLikeNet fork）里的 `RakPeer_0470.cpp` / `RakNetSocket2_0470.cpp` / `RakNetSocket2_Berkley_0470.cpp`。收到 OPEN_CONNECTION_REPLY_2 后双向 UDP 包外层加 zlib：前 4 字节大端=原长/2，第 5 字节最高位=原长&1，其余 31 bit + 第 9 字节最高 2 bit 编码压缩长度/4 与 %4，压缩数据整体右移 2 bit 并在末尾补 1 字节。
- 之前“解出 accepted 但收不到”的根因已找到：接收解压路径会把本地 `sockaddr_in sa` 的端口清零，导致压缩包源地址变成 `127.0.0.1:0`，`GetRemoteSystemFromSystemAddress` 找不到连接。修法是解压前把源地址写入 `recvFromStruct->systemAddress`。
- 加入包 0x35：不是 0.4.7.1 的位打包格式。按 NPC-VCMP `ConnectAsVCMPClient2` 反汇编：`03 0d c5 32` + `u32be 67700` + `u8 nameLen` + 名字 + `00` + 91 字节固定块（0x94 + 40×0x18 + 0xCA + 40×0x0C + 9 个 0）；首版用 0.4.7.1 加入格式会被服务端断开。
- JOIN 0x4C：头部与 0.4.7.1 相同，但文件清单不压缩：`u16 nFiles` + 每项 `SHA1[20]` + `u32 size` + `u16 nameLen` + name + 1 个 padding bit（BitStream 按位读）。
- store 请求 0x5B、聊天 0x6B、玩家文本 0x6D、stream 0x6F；可选出生 ID 0x45/0x46/0x47、SPECIAL_SIGNAL 0x4F、SPAWN_GRANTED 0x53。
- 接收路径修补：畸形/重传包不再 `exit(0)`；释放每包 `newdata`；仅在首字节为 0 时解压（正常压缩包头；避免未压缩重传包被误判）。
- 实测：本地资源服 10012（7 文件）与 10017（40 文件 store）完整下载，全部 SHA1 匹配；0.4.7.1 旧工具回归通过。
- 已知现象：如果前一次连接异常退出且服务端还保留对应 ghost 会话，同名快速重连可能被断开；用新 name 或等几秒即可。曾在多次异常退出后观察到服务端返回 0x80 开头的大包导致 JOIN 超时，新 name/等待后恢复，未定位到根因。

### 10.3 测试与验证方法（可复现）

- 启动 store 测试服（`.work/botstore/`）：v39 服务端 + server.cfg（port 10010、storeurl、plugins streamprobe），store 下放文件；streamprobe 在 OnPlayerConnect 调 `SendClientScriptData` 与 `SendClientMessage`。
- 监听：`tools/vcmpbot/build/vcmpbot listen --host 127.0.0.1 --port 10010 --name x --duration 4 --save-streams .work/bot_run/streams --jsonl .work/bot_run/e.jsonl`
- 下载：`... download --host 127.0.0.1 --port 10010 --out .work/bot_run/dl`；重跑观察 skip；`--force --only 'sub/*'` 观察过滤；sha1sum 对照。
- 出生：8192 服上 `--spawn` 后收到 chatprobe 的 4 条测试聊天（UTF-8 两条、GBK 一条、ASCII 一条），GBK 自动转成 UTF-8 显示。
- 抓包：`tcpdump -i lo -n -tt -x udp port 10010` / 10002 / 10003。
- 04rel004：`tools/vcmpbot/build/vcmpbot_old download --host 114.66.10.206 --port 8100 --out <dir>`；也可对本地旧服 10000（v23 04rel004）做同样测试。旧协议参考客户端与抓包脚本在 `.work/capture_oldjoin`、`.work/oldbot_test.cpp`、`.work/oldbot_dl.cpp`。
- 04rel006：`tools/vcmpbot/build/vcmpbot_rel006 download --host 127.0.0.1 --port 10013 --name rel006test --out <dir>`；资源在 `.work/svrs3/rel006/store`，本地服端口 10013。
- 0.4.7.0：`tools/vcmpbot/build/vcmpbot_0470 download --host 127.0.0.1 --port 10012 --name v470test --out <dir>`；资源在 `.work/svrs3/v470/store`（7 文件）和 `.work/svrs3/v470_big/store`（40 文件，端口 10017）。生成脚本 `.work/gen_store_resources.py`。
- 0.4.7.1 回归：本地 v39 `vcmpbot download`；SMOKE 测试 2/2 文件通过。

### 10.4 后续可做

- 0.4.7.0 的 UDP 压缩 fork 仍沿用旧版可靠性实现；评估把 SLikeNet master 的丢包修复移植到该 fork（尤其高丢包远程服务器）。
- 排查“连续异常退出/ghost 会话后出现 0x80 大包、JOIN 超时”的服务端行为（见 §10.2.3）。
- 为 0.4.7.0 / 04rel006 补充 `--spawn` 完整流程测试。
- 假人发聊天/指令（client 0x3F/0x40/0x41/0x3E 等）与登录脚本交互。
- 用 `--manifest` + 本地 cache 给启动器做资源预热/本地 HTTP store 反代。
- 把 stream 里的常见业务格式（如 stream 聊天协议）做成可插拔解析器。
