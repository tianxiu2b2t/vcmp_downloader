#!/usr/bin/env python3
"""Verify a downloaded store directory against a vcmpbot manifest.

Usage: python3 verify_manifest.py <manifest.json> <root-dir> [--gbk]

Handles 04rel004/04rel006 manifests where "size" is null (SHA1-only), and
tries both UTF-8 and GBK paths for non-ASCII names.
"""
import argparse
import hashlib
import json
import os


def find_file(root_bytes, name):
    encs = ['utf-8', 'gbk'] if ARGS.gbk else ['utf-8']
    for enc in encs:
        try:
            rel = name.encode(enc)
        except UnicodeEncodeError:
            continue
        p = os.path.join(root_bytes, rel)
        if os.path.isfile(p):
            return p
    # Last resort: literal string path (works for ASCII and UTF-8 filesystems).
    p = os.path.join(root_bytes, name.encode('utf-8', 'surrogateescape'))
    return p if os.path.isfile(p) else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('manifest')
    ap.add_argument('root')
    ap.add_argument('--gbk', action='store_true', help='also try GBK-encoded paths')
    args = ap.parse_args()
    global ARGS
    ARGS = args
    manifest = json.load(open(args.manifest, encoding='utf-8'))
    root_bytes = os.fsencode(args.root)
    ok = 0
    failed = []
    for f in manifest.get('files', []):
        p = find_file(root_bytes, f['name'])
        if p is None:
            failed.append('MISSING ' + f['name'])
            continue
        data = open(p, 'rb').read()
        sha1 = hashlib.sha1(data).hexdigest()
        size_ok = f.get('size') is None or len(data) == f['size']
        if sha1 == f.get('sha1', '').lower() and size_ok:
            ok += 1
        else:
            failed.append('BAD %s size=%d sha1=%s' % (f['name'], len(data), sha1))
    total = len(manifest.get('files', []))
    print('verified %d/%d, failed %d' % (ok, total, len(failed)))
    for line in failed:
        print(' ', line)
    raise SystemExit(0 if not failed and ok == total else 1)


ARGS = None
if __name__ == '__main__':
    main()
