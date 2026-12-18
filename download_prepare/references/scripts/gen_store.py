#!/usr/bin/env python3
"""Generate a small deterministic VC:MP store for local download tests.

Files: server_info.txt, hello.txt, notes/readme.txt, 'file with spaces.txt',
blob/random_64k.bin, blob/pattern_1m.bin, and optionally archive/sample.7z.
The manifest is written next to the store directory (resources_manifest.json).
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import tempfile
from pathlib import Path


def pseudo_bytes(seed: str, n: int) -> bytes:
    out = bytearray()
    i = 0
    while len(out) < n:
        out += hashlib.sha256((seed + ':' + str(i)).encode()).digest()
        i += 1
    return bytes(out[:n])


def find_7z(explicit: str | None):
    if explicit:
        return explicit if Path(explicit).is_file() else None
    for name in ('7z', '7za', '7zr'):
        p = shutil.which(name)
        if p:
            return p
    return None


def make_archive(store: Path, label: str, sevenzip: str | None) -> bool:
    if not sevenzip:
        return False
    archive = (store / 'archive' / 'sample.7z').resolve()
    archive.parent.mkdir(parents=True, exist_ok=True)
    tmp = Path(tempfile.mkdtemp(prefix='vcmp_store_archive_'))
    try:
        (tmp / 'inside').mkdir()
        (tmp / 'inside' / 'readme.txt').write_text(
            'VC:MP ' + label + ' store test archive\n', encoding='utf-8')
        env = dict(os.environ)
        env['HOME'] = str(tmp)
        result = subprocess.run(
            [sevenzip, 'a', '-t7z', str(archive), 'inside'],
            cwd=str(tmp), env=env, capture_output=True, text=True)
        if result.returncode != 0:
            print('warning: 7z failed:', result.returncode, result.stderr[-200:])
            return False
        return True
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def generate(label: str, out: Path, seed: str, sevenzip: str | None):
    out.mkdir(parents=True, exist_ok=True)
    (out / 'server_info.txt').write_text(
        'server: ' + label + '\nresources: vcmp download test set\n', encoding='utf-8')
    (out / 'hello.txt').write_text(
        'Hello from VC:MP ' + label + ' store test!\n', encoding='utf-8')
    (out / 'notes').mkdir(exist_ok=True)
    (out / 'notes' / 'readme.txt').write_text(
        'This is a test resource for VC:MP ' + label + '.\n'
        'Files include nested directories, a name with spaces, a 64 KiB random blob,\n'
        'a 1 MiB pattern blob and a small 7z archive.\n', encoding='utf-8')
    (out / 'file with spaces.txt').write_text(
        'name with spaces works (' + label + ')\n', encoding='utf-8')
    (out / 'blob').mkdir(exist_ok=True)
    (out / 'blob' / 'random_64k.bin').write_bytes(pseudo_bytes(seed + ':64k', 65536))
    (out / 'blob' / 'pattern_1m.bin').write_bytes(bytes(range(256)) * 4096)
    make_archive(out, label, sevenzip)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--label', required=True, help='server version label written into the files')
    ap.add_argument('--out', required=True, help='store directory to create')
    ap.add_argument('--seed', default=None, help='deterministic seed for random_64k.bin')
    ap.add_argument('--sevenzip', default=None, help='path to 7z/7za/7zr (optional)')
    ap.add_argument('--manifest', default=None, help='manifest path (default: <out>/../resources_manifest.json)')
    ap.add_argument('--force', action='store_true', help='replace an existing store directory')
    args = ap.parse_args()

    out = Path(args.out)
    if out.exists():
        if not args.force:
            raise SystemExit('refusing to overwrite existing store (use --force): ' + str(out))
        shutil.rmtree(out)
    seed = args.seed or args.label
    sevenzip = find_7z(args.sevenzip)
    if sevenzip is None:
        print('note: no 7z/7za/7zr found; archive/sample.7z will be omitted')
    generate(args.label, out, seed, sevenzip)
    manifest = Path(args.manifest) if args.manifest else (out.parent / 'resources_manifest.json')
    files = []
    for p in sorted(out.rglob('*')):
        if not p.is_file():
            continue
        data = p.read_bytes()
        files.append({
            'name': p.relative_to(out).as_posix(),
            'size': len(data),
            'sha1': hashlib.sha1(data).hexdigest(),
        })
    manifest.write_text(json.dumps({
        'server_version': args.label,
        'files': files,
    }, indent=2) + '\n', encoding='utf-8')
    print('wrote', out, 'with', len(files), 'files; manifest', manifest)


if __name__ == '__main__':
    main()
