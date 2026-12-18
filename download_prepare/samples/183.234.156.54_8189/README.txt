服务器: 183.234.156.54:8189
版本: VC:MP 0.4.7.1
服务器名: Cops vs Criminal
文件数: 111
总大小: 188734191 字节 (约 179.99 MiB)
校验: 全部文件大小与 SHA1 均与服务器 JOIN 清单一致 (111/111)

目录:
  store/          资源文件本体
  manifest.json   服务器下发的资源清单 (文件名/大小/SHA1)
  download.log / download.stdout.txt / events.jsonl  最终下载日志

说明:
- 全部 111 个文件均由修复后的 vcmpbot 通过 0x58 请求 + SLikeNet FileListTransfer 下载，
  没有使用任何人工拷贝/本地补文件。
- 期间发现旧内嵌 SLikeNet fork 在 UDP 丢包时会损坏大文件内容（大小正确但 SHA1 不符，
  重下每次内容不同）；已把内嵌 SLikeNet 升级到 master 并保留 VC:MP 消息 ID 顺序与协议号 47。
  升级后在 1% 丢包 UDP 代理下以及本服务器上都通过了完整 SHA1 校验。
- 文件名 vehicles/v6419_t0_p2_七浮扇五菱宏光S1.7z 在磁盘上按服务器原始字节 (GBK) 保存，
  与 Windows 客户端/服务端的文件名编码一致。
