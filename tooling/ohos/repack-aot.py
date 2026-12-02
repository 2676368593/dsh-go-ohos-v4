#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Put a freshly compiled ohos-aot bundle into a baseline HAP.

The Dart half of the app is compiled on a macOS runner (`.github/workflows/ohos-compile.yml`);
the ArkTS half, the native libraries and the engine runtime come from the baseline HAP this
repository ships by replacing only what the runner produces:

    libs/arm64-v8a/libapp.so
    resources/rawfile/flutter_assets/**

`flutter_assets` is synced as a whole directory: entries of the baseline that the bundle no
longer has are dropped, so assets removed upstream do not linger in the package. Everything
else (including `ets/*.abc` and `resources/rawfile/dsh-runtime/runtime.zip`, which must stay
STORED) keeps its bytes and its compress_type.

Usage:
    python3 tooling/ohos/repack-aot.py <ohos-aot dir> <baseline.hap> <out.hap>
"""
import os
import sys
import zipfile

ASSET_PREFIX = 'resources/rawfile/flutter_assets/'


def find(aot, names):
    for root, _, files in os.walk(aot):
        for name in names:
            if name in files:
                return os.path.join(root, name)
    return None


def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__.strip())
    aot, src, out = sys.argv[1], sys.argv[2], sys.argv[3]
    if not os.path.isdir(aot):
        raise SystemExit('not a directory: %s' % aot)
    if not os.path.isfile(src):
        raise SystemExit('baseline missing: %s' % src)

    libapp = find(aot, ('libapp.so', 'app.so'))
    if libapp is None:
        raise SystemExit('libapp.so not found under %s' % aot)

    assets_root = None
    for root, dirs, _ in os.walk(aot):
        if 'flutter_assets' in dirs:
            assets_root = os.path.join(root, 'flutter_assets')
            break
    if assets_root is None:
        raise SystemExit('flutter_assets not found under %s' % aot)

    replacements = {'libs/arm64-v8a/libapp.so': open(libapp, 'rb').read()}
    assets = 0
    for root, _, files in os.walk(assets_root):
        for name in files:
            full = os.path.join(root, name)
            rel = os.path.relpath(full, assets_root).replace('\\', '/')
            replacements[ASSET_PREFIX + rel] = open(full, 'rb').read()
            assets += 1

    out_dir = os.path.dirname(os.path.abspath(out))
    os.makedirs(out_dir, exist_ok=True)
    added = dropped = 0
    with zipfile.ZipFile(src) as zin, zipfile.ZipFile(out, 'w', allowZip64=True) as zout:
        seen = set()
        for info in zin.infolist():
            name = info.filename
            if name.startswith(ASSET_PREFIX) and not name.endswith('/') and name not in replacements:
                dropped += 1
                continue
            seen.add(name)
            payload = replacements.pop(name, None)
            if payload is None:
                payload = zin.read(name)
            zi = zipfile.ZipInfo(name, date_time=info.date_time)
            zi.compress_type = info.compress_type
            zi.external_attr = info.external_attr
            zout.writestr(zi, payload)
        for name, payload in replacements.items():
            if name in seen:
                continue
            zi = zipfile.ZipInfo(name, date_time=(2026, 12, 2, 0, 0, 0))
            zi.compress_type = zipfile.ZIP_DEFLATED
            zout.writestr(zi, payload)
            added += 1

    with zipfile.ZipFile(out) as z:
        assert z.testzip() is None
        lib = z.getinfo('libs/arm64-v8a/libapp.so')
        abc = z.getinfo('ets/modules.abc')
        rt = z.getinfo('resources/rawfile/dsh-runtime/runtime.zip')
        print('hap: %s (%d bytes, %d entries)' % (out, os.path.getsize(out), len(z.namelist())))
        print('libapp.so: %d bytes; modules.abc ct=%d; runtime.zip ct=%d; assets: %d; new: %d; dropped: %d'
              % (lib.file_size, abc.compress_type, rt.compress_type, assets, added, dropped))


if __name__ == '__main__':
    main()