# -*- coding: utf-8 -*-
"""Patch dsh-go 2.3.0 OHOS runtime: JS fallback for the packaged image codec.

On HarmonyOS 7 the bundled libdsh_image_codec.so can load and pass its identity
check yet fails every JPEG/PNG detect/encode (upstream #2992 / #4304 / #4469),
so all image attachments are rejected with session/attachment-invalid. This adds
a dependency-free header parser for probe/detect and lets normalize/request-image
pass the already admitted original bytes through when the native call fails.
(Docs and other files already work; only image attachments are affected.)

It also updates manifest.json (this file's sha256/size + a new runtimeVersion)
so the app re-extracts the bundled runtime on first launch.

用法:
  python patch_attach_230.py <rename后的.hap> <out.hap> [保存的runtime.zip路径]

Input:  dsh-go-2.3.0-ohos-unsigned.hap after rename_bundle.py
Output: renamed + attachment-fix HAP (runtimeVersion ohos-83e46477c327d4a816295b04)
"""
import hashlib
import io
import json
import sys
import zipfile

MEMBER = "files/node_modules/@deepseek-ai/dsh-attachment-local/lib/index.js"
MANIFEST_PATH = "node_modules/@deepseek-ai/dsh-attachment-local/lib/index.js"
HAP_MEMBER = "resources/rawfile/dsh-runtime/runtime.zip"

HELPERS = r'''
// OHOS: the packaged NDK image codec can be registered and still reject every
// JPEG/PNG on HarmonyOS 7 devices (upstream #2992 / #4304). Keep a small,
// dependency-free header reader as a fallback so image attachments stay
// usable; if the native call fails the admitted original bytes pass through.
function __jsImageFacts(data) {
	const b = data;
	const bad = () => new AttachmentError("Unsupported or malformed image data.", "INVALID_IMAGE");
	if (!(b instanceof Uint8Array) || b.length < 16) throw bad();
	if (b[0] === 0x89 && b[1] === 0x50 && b[2] === 0x4E && b[3] === 0x47 && b[12] === 0x49 && b[13] === 0x48 && b[14] === 0x44 && b[15] === 0x52) {
		const width = ((b[16] << 24) | (b[17] << 16) | (b[18] << 8) | b[19]) >>> 0;
		const height = ((b[20] << 24) | (b[21] << 16) | (b[22] << 8) | b[23]) >>> 0;
		if (width === 0 || height === 0) throw bad();
		return { mediaType: "image/png", width, height, depth: b[24] === 16 ? "ushort" : "uchar",
			space: "srgb", hasAlpha: b[25] === 4 || b[25] === 6, orientation: 1, animated: false };
	}
	if (b[0] === 0x47 && b[1] === 0x49 && b[2] === 0x46) {
		const width = b[6] | (b[7] << 8);
		const height = b[8] | (b[9] << 8);
		if (width === 0 || height === 0) throw bad();
		return { mediaType: "image/gif", width, height, depth: "uchar", space: "srgb", hasAlpha: true, orientation: 1, animated: true };
	}
	if (b.length >= 30 && b[0] === 0x52 && b[1] === 0x49 && b[2] === 0x46 && b[3] === 0x46 &&
		b[8] === 0x57 && b[9] === 0x45 && b[10] === 0x42 && b[11] === 0x50) {
		const fourcc = String.fromCharCode(b[12], b[13], b[14], b[15]);
		if (fourcc === "VP8X") {
			const width = 1 + (b[24] | (b[25] << 8) | (b[26] << 16));
			const height = 1 + (b[27] | (b[28] << 8) | (b[29] << 16));
			const flags = b[20];
			return { mediaType: "image/webp", width, height, depth: "uchar", space: "srgb",
				hasAlpha: (flags & 0x10) !== 0, orientation: 1, animated: (flags & 0x02) !== 0 };
		}
		if (fourcc === "VP8 ") {
			const width = (b[26] | (b[27] << 8)) & 0x3FFF;
			const height = (b[28] | (b[29] << 8)) & 0x3FFF;
			if (width === 0 || height === 0) throw bad();
			return { mediaType: "image/webp", width, height, depth: "uchar", space: "srgb", hasAlpha: false, orientation: 1, animated: false };
		}
		if (fourcc === "VP8L") {
			const bits = (b[21] | (b[22] << 8) | (b[23] << 16) | (b[24] << 24)) >>> 0;
			const width = (bits & 0x3FFF) + 1;
			const height = ((bits >>> 14) & 0x3FFF) + 1;
			return { mediaType: "image/webp", width, height, depth: "uchar", space: "srgb",
				hasAlpha: ((bits >>> 28) & 1) === 1, orientation: 1, animated: false };
		}
		throw bad();
	}
	if (b[0] === 0xFF && b[1] === 0xD8) {
		let i = 2;
		while (i + 4 <= b.length) {
			if (b[i] !== 0xFF) { i += 1; continue; }
			const marker = b[i + 1];
			if (marker === 0xD8 || marker === 0x01 || (marker >= 0xD0 && marker <= 0xD7)) { i += 2; continue; }
			if (marker === 0xD9 || marker === 0xDA) break;
			const len = (b[i + 2] << 8) | b[i + 3];
			if (len < 2) break;
			const isSof = (marker >= 0xC0 && marker <= 0xC3) || (marker >= 0xC5 && marker <= 0xC7) ||
				(marker >= 0xC9 && marker <= 0xCB) || (marker >= 0xCD && marker <= 0xCF);
			if (isSof) {
				if (i + 9 >= b.length) break;
				const height = (b[i + 5] << 8) | b[i + 6];
				const width = (b[i + 7] << 8) | b[i + 8];
				if (width === 0 || height === 0) throw bad();
				return { mediaType: "image/jpeg", width, height, depth: "uchar", space: "srgb",
					hasAlpha: b[i + 9] === 4, orientation: 1, animated: false };
			}
			i += 2 + len;
		}
		throw bad();
	}
	throw bad();
}
function __jsDetectFacts(data, limits) {
	const facts = __jsImageFacts(data);
	const maxSide = limits?.maxDimension ?? 0xffffffff;
	const maxPixels = limits?.maxPixels ?? Number.MAX_SAFE_INTEGER;
	if (facts.width * facts.height > maxPixels) throw new AttachmentError("Image exceeds the configured decoded-pixel limit.", "IMAGE_TOO_MANY_PIXELS");
	if (Math.max(facts.width, facts.height) > maxSide) throw new AttachmentError("Image exceeds the configured per-side pixel limit.", "IMAGE_DIMENSION_TOO_LARGE");
	return facts;
}
'''


def patch_js(js):
    s = js
    anchor = 'import { createLazyRequire } from "@deepseek-ai/dsh-lazy-require";\n'
    assert s.count(anchor) == 1
    s = s.replace(anchor, anchor + HELPERS, 1)
    repls = []
    old = '\tif (useOhosImageCodec) return callOhosImage("probe", [data], "INVALID_IMAGE", "Unsupported or malformed image data.");'
    new = '\tif (useOhosImageCodec) {\n\t\ttry {\n\t\t\treturn await callOhosImage("probe", [data], "INVALID_IMAGE", "Unsupported or malformed image data.");\n\t\t} catch {\n\t\t\treturn __jsImageFacts(data);\n\t\t}\n\t}'
    repls.append((old, new))
    old = '\tif (useOhosImageCodec) return callOhosImage("detect", [data, limits], "INVALID_IMAGE", "Unsupported or malformed image data.");'
    new = '\tif (useOhosImageCodec) {\n\t\ttry {\n\t\t\treturn await callOhosImage("detect", [data, limits], "INVALID_IMAGE", "Unsupported or malformed image data.");\n\t\t} catch {\n\t\t\treturn __jsDetectFacts(data, limits);\n\t\t}\n\t}'
    repls.append((old, new))
    old = '\tif (useOhosImageCodec) {\n\t\tconst { width, height } = initialDimensions(detected, policy);\n\t\tconst image = await encodeOhosImage(data, { width, height, maxBytes: policy.maxBytes });\n\t\treturn { data: image.data, mediaType: image.mediaType, width: image.width, height: image.height };\n\t}'
    new = '\tif (useOhosImageCodec) {\n\t\tconst { width, height } = initialDimensions(detected, policy);\n\t\ttry {\n\t\t\tconst image = await encodeOhosImage(data, { width, height, maxBytes: policy.maxBytes });\n\t\t\treturn { data: image.data, mediaType: image.mediaType, width: image.width, height: image.height };\n\t\t} catch {\n\t\t\t// Native codec refused the image: keep the already admitted original bytes.\n\t\t\treturn { data, mediaType: detected.mediaType, width: detected.width, height: detected.height };\n\t\t}\n\t}'
    repls.append((old, new))
    old = '\t\tconst encoded = useOhosImageCodec\n\t\t\t? await encodeOhosImage(attachment.data, { width: dimensions.width, height: dimensions.height, maxBytes: target.imageTargetBytes })\n\t\t\t: await encodeFirstWithinLimit(encodingLadder(pipeline(attachment, dimensions), hasAlpha), target.imageTargetBytes);'
    new = '\t\tlet encoded;\n\t\tif (useOhosImageCodec) {\n\t\t\ttry {\n\t\t\t\tencoded = await encodeOhosImage(attachment.data, { width: dimensions.width, height: dimensions.height, maxBytes: target.imageTargetBytes });\n\t\t\t} catch {\n\t\t\t\t// Codec refused the image: send the original normalized bytes when they fit.\n\t\t\t\tif (attachment.data.byteLength > target.maxImageBytes) throw new AttachmentError(`Image cannot be re-encoded without the native codec and exceeds the ${target.maxImageBytes}-byte request limit.`, "IMAGE_REQUEST_TOO_LARGE");\n\t\t\t\treturn { data: attachment.data, mediaType: source.mediaType, width: source.width, height: source.height };\n\t\t\t}\n\t\t} else {\n\t\t\tencoded = await encodeFirstWithinLimit(encodingLadder(pipeline(attachment, dimensions), hasAlpha), target.imageTargetBytes);\n\t\t}'
    repls.append((old, new))
    for old, new in repls:
        assert s.count(old) == 1, "patch anchor not unique/found: " + old[:80]
        s = s.replace(old, new, 1)
    return s


def main():
    if len(sys.argv) < 3:
        sys.exit("用法: python patch_attach_230.py <rename后的.hap> <out.hap> [保存的runtime.zip路径]")
    src_hap, out_hap = sys.argv[1], sys.argv[2]
    out_runtime = sys.argv[3] if len(sys.argv) > 3 else None

    with zipfile.ZipFile(src_hap) as zh:
        runtime_bytes = zh.read(HAP_MEMBER)

    with zipfile.ZipFile(io.BytesIO(runtime_bytes)) as z:
        manifest = json.loads(z.read("manifest.json"))
        js = z.read(MEMBER).decode("utf-8")
        entry = next(f for f in manifest["files"] if f["path"] == MANIFEST_PATH)
        assert hashlib.sha256(js.encode("utf-8")).hexdigest() == entry["sha256"], "source JS does not match manifest"
        assert entry["size"] == len(js.encode("utf-8"))

        fixed = patch_js(js).encode("utf-8")
        new_sha = hashlib.sha256(fixed).hexdigest()
        entry["sha256"] = new_sha
        entry["size"] = len(fixed)
        old_version = manifest["runtimeVersion"]
        manifest["runtimeVersion"] = "ohos-" + hashlib.sha256((old_version + "\n" + new_sha).encode()).hexdigest()[:24]
        manifest_bytes = json.dumps(manifest, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
        print("JS: %d -> %d bytes, sha256 %s" % (len(js.encode("utf-8")), len(fixed), new_sha))
        print("runtimeVersion: %s -> %s" % (old_version, manifest["runtimeVersion"]))

        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w", allowZip64=True) as zout:
            for info in z.infolist():
                if info.filename == "manifest.json":
                    data = manifest_bytes
                elif info.filename == MEMBER:
                    data = fixed
                else:
                    data = z.read(info.filename)
                zout.writestr(info, data)
        patched_bytes = buf.getvalue()

    with zipfile.ZipFile(io.BytesIO(patched_bytes)) as z:
        assert z.testzip() is None
        assert len(z.namelist()) == 18564
        m = json.loads(z.read("manifest.json"))
        e = next(f for f in m["files"] if f["path"] == MANIFEST_PATH)
        assert e["sha256"] == new_sha and e["size"] == len(fixed)
        assert z.read(MEMBER) == fixed
    if out_runtime:
        open(out_runtime, "wb").write(patched_bytes)
    print("runtime.zip: %d bytes, sha256 %s" % (len(patched_bytes), hashlib.sha256(patched_bytes).hexdigest()))

    with zipfile.ZipFile(src_hap) as zin, zipfile.ZipFile(out_hap, "w", allowZip64=True) as zout:
        replaced = 0
        for info in zin.infolist():
            data = patched_bytes if info.filename == HAP_MEMBER else zin.read(info.filename)
            replaced += info.filename == HAP_MEMBER
            zout.writestr(info, data)
        assert replaced == 1
    with zipfile.ZipFile(out_hap) as z:
        assert z.testzip() is None
        mm = json.loads(z.read("module.json"))
        assert mm["app"]["bundleName"] == "com.ztiehan.dshapp" and mm["app"]["versionName"] == "2.3.0"
        print("HAP: %s  %d bytes  sha256 %s" % (
            out_hap, __import__("os").path.getsize(out_hap), hashlib.sha256(open(out_hap, "rb").read()).hexdigest()))


if __name__ == "__main__":
    main()
