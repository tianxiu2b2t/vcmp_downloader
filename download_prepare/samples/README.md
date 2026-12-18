# 真实服务器下载样本

这里保存两次真实下载的 manifest、日志和 README，不包含大体积 payload：

| 目录 | 服务器 | 版本 | 文件数 | 字节数 | 备注 |
|---|---|---|---|---|---|
| `183.234.156.54_8189/` | 183.234.156.54:8189 | 0.4.7.1 | 111 | 188,734,191 | manifest 含 size；曾用 1% 丢包代理验证 |
| `114.66.10.206_8100/` | 114.66.10.206:8100 | 04rel004 | 217 | 124,989,058 | manifest size 为 null；213 个传输 + 4 个同 SHA1 补齐 |

每个目录包含：

- `README.txt`：当时的下载说明和校验结果；
- `manifest.json`：服务器 JOIN 给出的文件清单（SHA1，部分有 size）；
- `download.log`：下载日志；
- `events.jsonl`：机器可读事件日志样本。

完整 store 在原工作区：

- `/develop/vcmp/game/downloads/183.234.156.54_8189/store/`
- `/develop/vcmp/game/downloads/114.66.10.206_8100/store/`

如果这些路径仍可访问，可以用 `../references/scripts/verify_manifest.py` 对 manifest 和 store 校验。
