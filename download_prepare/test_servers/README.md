# 本地资源测试服务器

这些测试服务器和资源来自主工作区快照（2026-12-18）。四个目录各自包含：

| 目录 | VC:MP 版本 | 端口 | 服务端二进制来源 | 客户端二进制 |
|---|---|---|---|---|
| `v470/` | 0.4.7.0 (v38) | 10112 | `.work/svrs2/v470/mpsvrrel64` | `prebuilt/.../vcmpbot_0470` |
| `v471/` | 0.4.7.1 (v39) | 10113 | `.work/svrs2/v471/mpsvrrel64` | `prebuilt/.../vcmpbot` |
| `rel004/` | 04rel004 (v23) | 10114 | `.work/svrs2/rel004/mpsvrrel64` | `prebuilt/.../vcmpbot_old` |
| `rel006/` | 04rel006 (v34) | 10115 | `.work/svrs2/rel006/mpsvrrel64` | `prebuilt/.../vcmpbot_rel006` |

每个目录有 `server.cfg`、Linux x86_64 的 `mpsvrrel64`、`store/`（7 个测试文件）和
`resources_manifest.json`。没有加载游戏模式脚本或插件；只用来测试 store 内容下发。

## 启动

在各自目录中启动（root 下需要加 `-allow-server-runas-root`）：

```bash
cd v470   && ./mpsvrrel64 -allow-server-runas-root
cd v471   && ./mpsvrrel64 -allow-server-runas-root
cd rel004 && ./mpsvrrel64 -allow-server-runas-root
cd rel006 && ./mpsvrrel64 -allow-server-runas-root
```

如果端口冲突，修改对应 `server.cfg` 第一行。服务端只在启动时扫描 `store/`；改动 store 后要重启。

## 下载测试

从 `download_prepare/` 根目录运行：

```bash
./prebuilt/linux-x86_64/vcmpbot_0470 download --host 127.0.0.1 --port 10112 \
  --name dl470_$RANDOM --out /tmp/store470
./prebuilt/linux-x86_64/vcmpbot download --host 127.0.0.1 --port 10113 \
  --name dl471_$RANDOM --out /tmp/store471
./prebuilt/linux-x86_64/vcmpbot_old download --host 127.0.0.1 --port 10114 \
  --name dl004_$RANDOM --out /tmp/store004
./prebuilt/linux-x86_64/vcmpbot_rel006 download --host 127.0.0.1 --port 10115 \
  --name dl006_$RANDOM --out /tmp/store006
```

校验：

```bash
python3 ../references/scripts/verify_manifest.py resources_manifest.json /tmp/store470
```

目录里的 7 个文件包括：`server_info.txt`、`hello.txt`、`notes/readme.txt`、
`file with spaces.txt`、`blob/random_64k.bin`、`blob/pattern_1m.bin`、`archive/sample.7z`。
其中 04rel004/04rel006 的 JOIN 没有文件大小，manifest 里 `size` 为 `null`。

## 重新生成测试资源

```bash
python3 ../references/scripts/gen_store.py --label 0.4.7.0 --out store --force
```

如果需要 `archive/sample.7z`，机器上要有 `7z`（或 `--sevenzip /path/to/7z`）；没有时会只生成 6 个文件。

## 注意

- 请为每次连接使用不同的 `--name`；异常退出留下 ghost 时，同名快速重连可能被断开。
- 这些服务端二进制按 Linux x86_64 复制，来自 VC:MP 各版本服务端包；运行时如果非 root 可以省略
  `-allow-server-runas-root`。
