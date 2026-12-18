服务器: 114.66.10.206:8100
版本: VC:MP 04rel004 (RakNet protocol 6)
服务器名: 极限竞速 Extreme Racing
文件数: 217
总大小: 124989058 字节 (约 119.2 MiB)
校验: 全部文件 SHA1 与服务器 JOIN 清单一致 (217/217)

目录:
  store/          资源文件本体
  manifest.json   服务器下发的资源清单 (文件名/SHA1；04rel004 无文件大小，size 为 null)
  download.log / download.stdout.txt / events.jsonl  最终下载日志

说明:
- 使用 tools/vcmpbot/build/vcmpbot_old 通过 0x98 加入、0xAF JOIN、0xB8 store 请求 + SLikeNet FileListTransfer 下载。
- 服务器按 SHA1 去重：213 个文件由服务端传输，另外 4 个条目因与已收到的文件 SHA1 相同
  而未被服务端单独发送，工具用已校验的同内容文件补齐（日志中的 [dup] 行）：
    sprites/Weapon 13.png <- sprites/Weapon 12.png
    sprites/Tip Race.png <- sprites/Tip Null.png
    sprites/Tip Treasure Hunting.png <- sprites/Tip Null.png
    sprites/Weapon 1.png <- sprites/Weapon 0.png
- 最终 217/217 个文件全部通过 SHA1 校验。
