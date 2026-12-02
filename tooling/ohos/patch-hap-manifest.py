#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Rewrite the version the system shows for the HAP.

The baseline HAP comes from the package built for 1.4.0, so its `module.json` says
`versionName 1.4.0` / `versionCode 1` no matter which Dart half is inside: the app's own
Settings › About shows Flutter's `AppInfo.version`, but the system's app-info page reads
`module.json`. This rewrites those two fields before signing, so both agree and an install
is a real upgrade rather than a same-version replace.

`minAPIVersion` / `targetAPIVersion` are left alone.

Usage:
    python3 tooling/ohos/patch-hap-manifest.py <in.hap> <out.hap> <versionName> <versionCode>
"""
import json
import sys
import zipfile


def main():
    if len(sys.argv) != 5:
        raise SystemExit(__doc__.strip())
    src, out, name, code = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
    with zipfile.ZipFile(src) as zin:
        manifest = json.loads(zin.read('module.json').decode('utf-8'))
        app = manifest.setdefault('app', {})
        before = (app.get('versionName'), app.get('versionCode'))
        app['versionName'] = name
        app['versionCode'] = code
        payload = json.dumps(manifest, ensure_ascii=False, separators=(',', ':')).encode('utf-8')

        with zipfile.ZipFile(out, 'w', allowZip64=True) as zout:
            for info in zin.infolist():
                body = payload if info.filename == 'module.json' else zin.read(info.filename)
                zi = zipfile.ZipInfo(info.filename, date_time=info.date_time)
                zi.compress_type = info.compress_type
                zi.external_attr = info.external_attr
                zout.writestr(zi, body)

    with zipfile.ZipFile(out) as z:
        assert z.testzip() is None
        after = json.loads(z.read('module.json').decode('utf-8'))['app']
        print('module.json versionName %r/%r -> %r/%r'
              % (before[0], before[1], after['versionName'], after['versionCode']))


if __name__ == '__main__':
    main()