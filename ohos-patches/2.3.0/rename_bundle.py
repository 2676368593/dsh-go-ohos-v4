# -*- coding: utf-8 -*-
"""等长替换上游 HAP 的 bundleName，生成可签名的包（不签名）。

用法: python rename_bundle.py <src.hap> <out.hap> [new_bundle_name]

上游官方 HAP 的包名是 ccchimneyyy.dsh.go（18 字符），第三方拿不到这个包名的
调试 Profile，需要换成自己 AGC 应用的同长度包名（默认 com.ztiehan.dshapp）。

原理：panda_file (abc) 的字符串表是按 [长度码][内容][0x00] 首尾相接的，
bundleName 被编进模块记录名/导入描述符，长度变化 1 字节就会让后面偏移全部失效。
所以新包名必须与旧包名等长；替换后重算每个 abc 头部 adler32 checksum。
"""
import json
import sys
import zipfile
import zlib

OLD = b"ccchimneyyy.dsh.go"
if len(sys.argv) < 3:
    sys.exit("用法: python rename_bundle.py <src.hap> <out.hap> [new_bundle_name]")
SRC = sys.argv[1]
OUT = sys.argv[2]
NEW_NAME = sys.argv[3] if len(sys.argv) > 3 else "com.ztiehan.dshapp"
NEW = NEW_NAME.encode()

assert len(NEW) == len(OLD), "新包名必须正好 %d 字节，现在是 %d" % (len(OLD), len(NEW))
assert OLD != NEW

with zipfile.ZipFile(SRC) as zin, zipfile.ZipFile(OUT, "w", allowZip64=True) as zout:
    replaced_total = 0
    for info in zin.infolist():
        data = zin.read(info.filename)
        n = data.count(OLD)
        if n:
            is_abc = info.filename.endswith(".abc")
            if is_abc:
                stored = int.from_bytes(data[8:12], "little")
                calc = zlib.adler32(data[12:]) & 0xFFFFFFFF
                print("  %s: 原 checksum stored=%08x calc=%08x %s" % (
                    info.filename, stored, calc, "OK" if stored == calc else "MISMATCH"))
            data = data.replace(OLD, NEW)
            if is_abc:
                data = bytearray(data)
                data[8:12] = (zlib.adler32(bytes(data[12:])) & 0xFFFFFFFF).to_bytes(4, "little")
                data = bytes(data)
            left = data.count(OLD)
            print("  %-42s 替换 %3d 处，残留 %d，长度不变(%d)" % (info.filename, n, left, len(data)))
            assert left == 0, "还有残留"
            replaced_total += n
        zout.writestr(info, data)

print("共替换 %d 处 -> %s (%d 字节)" % (replaced_total, NEW_NAME, len(NEW)))

with zipfile.ZipFile(OUT) as z:
    assert z.testzip() is None
    mm = json.loads(z.read("module.json"))
    pp = json.loads(z.read("pack.info"))
    ab = z.read("ets/modules.abc")
    wa = z.read("ets/widgets.abc")
    assert mm["app"]["bundleName"] == NEW_NAME
    assert pp["summary"]["app"]["bundleName"] == NEW_NAME
    assert b"L" + NEW + b"/entry/ets/entryability/EntryAbility;" in ab
    assert OLD not in ab and OLD not in wa
    assert b"L" + OLD not in ab
    assert len(z.namelist()) == len(zipfile.ZipFile(SRC).namelist())
    print("产物: %s  条目 %d" % (OUT, len(z.namelist())))
    print("bundleName=%s versionName=%s versionCode=%s minAPI=%s targetAPI=%s" % (
        mm["app"]["bundleName"], mm["app"]["versionName"], mm["app"]["versionCode"],
        mm["app"]["minAPIVersion"], mm["app"]["targetAPIVersion"]))
