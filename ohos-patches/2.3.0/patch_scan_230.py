# -*- coding: utf-8 -*-
"""Patch dsh-go 2.3.0 HAP: HMS Kit module requests use ':' instead of '.'.

The public OHOS HAP is built through --hms-stubs, so ArkTS lowers HMS Kit imports
to old-style dotted module requests (@hms.core.scan.scanBarcode). HarmonyOS 7
resolves @hms:<pkg> names, so the dynamic import throws, loadScanKit() swallows
it and the in-app scanner silently stays unavailable (upstream #2182 / #3799 /
#3843 / #4470). Replace the 7 '@hms.' request names with '@hms:' (equal length),
then recompute the panda abc header checksum (adler32 of bytes[12:] at offset 8).

同一改法也恢复其余 HMS Kit 的模块加载（分享、语音识别、TTS、PDF、AppGallery）。

用法:
  python patch_scan_230.py <attachfix后的.hap> <out.hap>
Input:  renamed + attachment-fix HAP (runtimeVersion ohos-83e46477c327d4a816295b04)
Output: dsh-go-v7.0-unsigned.hap（未签名，签名用 hap-sign-tool）
"""
import hashlib
import io
import json
import os
import sys
import zipfile
import zlib

MEMBER = "ets/modules.abc"
OLD = b"@hms."
NEW = b"@hms:"
EXPECTED_HITS = 7
EXPECTED_RUNTIME = "ohos-83e46477c327d4a816295b04"


def main():
    if len(sys.argv) < 3:
        sys.exit("用法: python patch_scan_230.py <attachfix后的.hap> <out.hap>")
    src_hap, out_hap = sys.argv[1], sys.argv[2]
    with zipfile.ZipFile(src_hap) as z:
        orig = z.read(MEMBER)
        assert len(orig) == 1937824, len(orig)
        stored = int.from_bytes(orig[8:12], "little")
        calc = zlib.adler32(orig[12:]) & 0xFFFFFFFF
        assert stored == calc, "source abc checksum mismatch"
        hits = orig.count(OLD)
        assert hits == EXPECTED_HITS, "expected %d @hms. names, found %d" % (EXPECTED_HITS, hits)

        patched = bytearray(orig.replace(OLD, NEW))
        assert len(patched) == len(orig)
        patched[8:12] = (zlib.adler32(bytes(patched[12:])) & 0xFFFFFFFF).to_bytes(4, "little")
        patched = bytes(patched)
        assert patched.count(OLD) == 0 and patched.count(NEW) == 7
        assert b"@hms:core.scan.scanBarcode\x00" in patched and b"@hms:core.scan.scanCore\x00" in patched
        # Only the 7 names (dot -> colon) and the 4-byte header checksum may differ.
        diffs = [i for i in range(len(orig)) if orig[i] != patched[i]]
        expected = set()
        for i in range(len(orig) - len(OLD) + 1):
            if orig[i:i + len(OLD)] == OLD:
                expected.add(i + 4)
        assert len(expected) == 7, expected
        assert set(diffs) - set(range(8, 12)) == expected, sorted(diffs)[:20]
        assert set(diffs) <= (set(range(8, 12)) | expected), sorted(diffs)[:20]

        with zipfile.ZipFile(out_hap, "w", allowZip64=True) as zout:
            replaced = 0
            for info in z.infolist():
                data = patched if info.filename == MEMBER else z.read(info.filename)
                replaced += info.filename == MEMBER
                zout.writestr(info, data)
            assert replaced == 1

    with zipfile.ZipFile(out_hap) as z:
        assert z.testzip() is None
        assert len(z.namelist()) == 451
        abc = z.read(MEMBER)
        assert abc == patched
        assert int.from_bytes(abc[8:12], "little") == (zlib.adler32(abc[12:]) & 0xFFFFFFFF)
        mm = json.loads(z.read("module.json"))
        assert mm["app"]["bundleName"] == "com.ztiehan.dshapp" and mm["app"]["versionName"] == "2.3.0"
        r = z.read("resources/rawfile/dsh-runtime/runtime.zip")
        rm = json.loads(zipfile.ZipFile(io.BytesIO(r)).read("manifest.json"))
        assert rm["runtimeVersion"] == EXPECTED_RUNTIME, rm["runtimeVersion"]
        print("abc: %d bytes, checksum %08x -> %08x, @hms. -> @hms: x%d" % (
            len(abc), stored, int.from_bytes(abc[8:12], "little"), hits))
        print("HAP: %s  %d bytes  sha256 %s" % (
            out_hap, os.path.getsize(out_hap), hashlib.sha256(open(out_hap, "rb").read()).hexdigest()))
        print("runtimeVersion kept:", rm["runtimeVersion"])


if __name__ == "__main__":
    main()
