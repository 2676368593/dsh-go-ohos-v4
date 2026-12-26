# v7.0（2.3.0）产物级补丁

v7.0 的未签名 HAP 基于上游官方的 `dsh-go-2.3.0-ohos-unsigned.hap`
（`167,594,318` 字节，sha256 `37f76c8c0f56a4ad64dd72a3639aa8db241c9dfd94fb362ed0cdbd8bc6a997b0`），
**不重编 Dart/ArkTS**，只用下面三个脚本做产物级修补，结果确定性可复现。

| 脚本 | 作用 | 产出 sha256 |
|---|---|---|
| `rename_bundle.py` | 等长改包名 `ccchimneyyy.dsh.go` → `com.ztiehan.dshapp`（357 处） | 中间包 |
| `patch_attach_230.py` | runtime 的 `dsh-attachment-local` 加图片头解析回退 + encode 失败原图直通；同步 manifest / runtimeVersion | 中间包 `925df5f9…fbe0`（169,784,048 字节） |
| `patch_scan_230.py` | `ets/modules.abc` 里 7 处 `@hms.` → `@hms:`，重算 abc adler32 | **`a424c9b6cd10325c83e857d024c71f27a95c71f2886a6700135df1162220c87b`**（169,784,048 字节） |

最终未签名包即 v7.0 Release 资产 `dsh-go-v7.0-unsigned.hap`。
本机调试证书（`key2.p12` / `key2.cer` / `key3.p7b`，仓库外）签名的成品为
`169,873,918` 字节 · sha256 `91AA4C4D42AC3EF5BBF3794BEFB6BE5C759CA5E17F9FA7CFA48162A1F33A7708`。

## 1. 等长改包名（`rename_bundle.py`）

- 上游包名 `ccchimneyyy.dsh.go`（18 字符）→ `com.ztiehan.dshapp`（18 字符），共 357 处：
  `module.json` 1、`pack.info` 1、`resources/base/profile/shortcuts_config.json` 2、
  `ets/modules.abc` 350、`ets/widgets.abc` 3；两个 abc 重算头部 adler32 checksum。
- 为什么必须等长：panda abc 的字符串表按 `[长度码][内容][0x00]` 首尾相接，包名长度变 1 字节，
  后面所有字符串偏移全部失效（`Invalid file offset, from method: GetSpanFromId`）。
- 原因：调试/发布 Profile 的包名必须与 HAP 一致，第三方没有 `ccchimneyyy.dsh.go` 的 Profile。
- `libnode.so`、`libdsh_image_codec.so`、`runtime.zip` 等其余文件本步不动。

## 2. 图片附件回退（`patch_attach_230.py`）

上游 issue：**#4469**（我们提交的 2.3.0 / HarmonyOS 7.0.0.115 / VOL-AL00 报告）、
**#4304**（2.3.0，另一台 HarmonyOS 7 设备）、**#2992**（1.7.0 插桩定位）。

- **现象**：本机引擎下图片附件全部失败，红条「发送失败：这个附件发不了」；展开后
  `session/attachment-invalid` / `Unsupported or malformed image data.` / `{"reason":"INVALID_IMAGE"}`，
  普通 PNG 还可能在 encode 阶段报 `ATTACHMENT_WRITE_FAILED`（`Unable to convert image to the verified normalized form.`）。
  文档类附件正常。
- **原因**：官方 HAP 已带 `libs/arm64-v8a/libdsh_image_codec.so`（424,104 字节），组件能加载、
  `codecIdentity` 校验通过，但在 HarmonyOS 7 真机上 `inspect()/detect()/encode()` 对合法 PNG/JPEG 失败
  （引擎 stdout 里可见 `current ifd->count 5/8` 后即失败）。`@deepseek-ai/dsh-attachment-local` 的
  openharmony 分支只走这个原生组件（`useOhosImageCodec`），没有 sharp 回退；`ohosImageError()` 还把原生错误码
  映射成 `INVALID_IMAGE` / `ATTACHMENT_WRITE_FAILED`，真实 `nativeCode` / `nativeStatus` 被 `cause` 吞掉。
- **改动**（`runtime.zip` 内 `files/node_modules/@deepseek-ai/dsh-attachment-local/lib/index.js`）：
  1. 顶部加无依赖的图片头解析 `__jsImageFacts` / `__jsDetectFacts`（PNG / JPEG / GIF / WebP，含 VP8X/VP8/VP8L；
     按 `limits` 校验像素总数与边长，非法数据抛 `INVALID_IMAGE`）。
  2. `probeImage` / `detectImage`：OHOS 分支先调原生 `callOhosImage("probe"/"detect", ...)`，失败回退 JS 头解析。
  3. `normalizeImage`：OHOS 分支原生 `encodeOhosImage` 失败时返回原字节 + 检测到的格式/宽高。
  4. `createRequestImage`：OHOS 分支原生 `encodeOhosImage` 失败时，原图字节 ≤ `target.maxImageBytes`
     则原字节直通，否则抛 `IMAGE_REQUEST_TOO_LARGE`（`created.data === attachment.data`，上层会跳过
     `verifyRequestImage` 的 WeakSet 校验）。
  5. 同步改 `manifest.json` 中该文件的 `sha256` / `size`（58,047 → 62,986 字节，
     sha256 `779b45cada7cc6b238e400c2f805b234874966e24d2054aed8a404da40486022`），
     并把 `runtimeVersion` 从 `ohos-ac2b3ed5b8320ebcee99c12b` 改为 **`ohos-83e46477c327d4a816295b04`**。
     不改 `runtimeVersion` 的话 App 会认为运行时已装过、继续用旧解包树。
- **代价**：图片不再重编码 / 降采样 / 转 sRGB / 清 EXIF，模型收到的是原图字节（更费 token；大图可能超请求字节上限）；
  原型 codec 可用时行为不变。**彻底修法**仍是原生侧修好 OHOS `libdsh_image_codec.so`（见 issue #4469 的建议）。

## 3. HMS Kit 模块名冒号化（`patch_scan_230.py`）

上游 issue：**#4470**（我们提交的 2.3.0 报告）、**#3799**（1.9.2 扫码不可用）、**#3843**（2.0.0 同一根因与补丁）。

- **现象**：远程主机 → 扫一扫连接电脑 → 扫码配对电脑 → 点「扫码」只提示「二维码识别器不可用。可以粘贴配对链接继续配对。」，
  拉不起系统扫码页；粘贴配对链接正常。
- **原因**：官方 HAP（`--hms-stubs` 编译 ArkTS）的 `ets/modules.abc` 里 7 个 HMS Kit 模块请求仍是旧**点号**形态，
  而 HarmonyOS 7 运行时按 `@hms:` 解析（同一份 abc 里 `@ohos:` 都是冒号形态）。`HmsScanKit` 的 `import()`
  抛 `Cannot find module '@hms.core.scan.scanBarcode'`，被 `loadScanKit()` 的 `catch` 吞掉。
- **改动**：`ets/modules.abc`（1,937,824 字节）里 7 处 `@hms.` 等长改成 `@hms:`（只改 7 个 `.` 字节，文件长度不变），
  重算 panda abc 头部 `bytes[8:12] = little-endian(adler32(bytes[12:]))`（`758b2e02` → `4c672e56`）。
  脚本逐字节校验：差异集合 == 7 个点 + 头部校验字节，其余一致。
- 7 个模块：

| 修复前 | 修复后 | Kit |
|---|---|---|
| `@hms.core.scan.scanBarcode` | `@hms:core.scan.scanBarcode` | ScanKit |
| `@hms.core.scan.scanCore` | `@hms:core.scan.scanCore` | ScanKit |
| `@hms.collaboration.systemShare` | `@hms:collaboration.systemShare` | ShareKit |
| `@hms.ai.speechRecognizer` | `@hms:ai.speechRecognizer` | CoreSpeechKit |
| `@hms.ai.textToSpeech` | `@hms:ai.textToSpeech` | CoreSpeechKit |
| `@hms.officeservice.pdfservice` | `@hms:officeservice.pdfservice` | PDFKit |
| `@hms.core.appgalleryservice.productViewManager` | `@hms:core.appgalleryservice.productViewManager` | AppGallery |

- 扫码已实测能拉起系统扫码页；其余 4 个 Kit（分享、语音识别、TTS、PDF、AppGallery）只验证了模块名改对，未逐个做功能验证。

## 2.3.0 上游自带：small-icu `Intl.Segmenter` 闪退修复

2.0.0 时「启动引擎就闪退」（#3704，`libnode.so` small-icu 下 `Intl.Segmenter.prototype.segment()` SIGSEGV）由上游在 2.3.0 修复：
`runtime/ohos/preload.mjs` 顶部 `await import('./intl-segmenter.mjs')`，`files/runtime/ohos/intl-segmenter.mjs`
是纯 JS 的 `Intl.Segmenter` 回退。因此 v7.0 **不需要** 2.0.0 那套 preload 补丁；
从 v2.0.0 的补丁包升级时，App 会检测到 `runtimeVersion` 变化并执行「正在更新运行环境」，把本地补丁运行时换回官方运行时。

## 复现 v7.0 未签名包

在空目录放入官方 `dsh-go-2.3.0-ohos-unsigned.hap`，然后：

```bash
python3 rename_bundle.py dsh-go-2.3.0-ohos-unsigned.hap 01-renamed.hap com.ztiehan.dshapp
python3 patch_attach_230.py 01-renamed.hap 02-attachfix.hap runtime-attachfix.zip
python3 patch_scan_230.py 02-attachfix.hap dsh-go-v7.0-unsigned.hap
```

- 只依赖 Python 3 标准库。三行跑完约 12 秒；`dsh-go-v7.0-unsigned.hap` 应为
  **169,784,048 字节**，sha256 **`a424c9b6cd10325c83e857d024c71f27a95c71f2886a6700135df1162220c87b`**。
- 签名（在仓库外用你自己的调试证书 / Profile；Profile 包名须为 `com.ztiehan.dshapp`，或自己等长改的包名）：

```powershell
& $java -jar $jar sign-app -keyAlias "<alias>" -signAlg "SHA256withECDSA" -mode "localSign" `
  -appCertFile "<cert>.cer" -profileFile "<profile>.p7b" `
  -inFile "dsh-go-v7.0-unsigned.hap" -outFile "dsh-go-v7.0-signed.hap" `
  -keystoreFile "<key>.p12" -keyPwd "<pwd>" -keystorePwd "<pwd>" -profileSigned "1"
```

## 真机验证（HUAWEI Pura X View，`VOL-AL00`，HarmonyOS 7.0.0.115，API 26）

- `hdc install -r` 覆盖安装成功（`versionName 2.3.0` / `versionCode 1`）；首次启动自动「正在更新运行环境」
  （对话和文件保留）→ 运行时 `ohos-83e46477c327d4a816295b04`；引擎启动、模型列表 `loaded 2 model(s)` 后进程持续存活
  （2.0.0 的 SIGSEGV 不复现）。
- 图片：相册截图发送不再报 `attachment-invalid`，会话正常继续响应；主机上用真实 PNG / JPEG / WebP / GIF
  单测了 JS 头解析（格式、宽高、非法数据拒绝、limits 校验）。
- 扫码：`远程主机 → 扫一扫连接电脑 → 扫码配对电脑 → 扫码` 拉起系统扫码页（相机预览、安全提示、图库入口正常），
  退出后回到 App；hilog 里 `com.huawei.hms.scanservice` 被拉起。未对着真实配对二维码跑完整配对（需电脑端生成配对码）。
