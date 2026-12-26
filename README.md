# DSH Go · 鸿蒙侧构建 v7.0

本仓库发布上游 [dsh-Go](https://github.com/ccch1mneyyy/dsh-Go) 的鸿蒙（HarmonyOS）安装包及鸿蒙侧修复。

- **v7.0（当前，2026-12-26）**：基于上游官方 **2.3.0** 鸿蒙 HAP 做**产物级修补**——等长改包名 `com.ztiehan.dshapp`、图片附件原生 codec 失败时的 JS 回退（runtime 补丁）、`ets/modules.abc` 的 7 处 HMS 模块名由点号改冒号（恢复扫码，并同时恢复语音 / PDF / 分享等 HMS Kit 的模块加载）。修补脚本与复现步骤见 [`ohos-patches/2.3.0/`](ohos-patches/2.3.0/README.md)。**本版没有把 2.3.0 源码同步进仓库**：v7.0 的包是对官方 HAP 的二进制级修补，源码树仍是 v6.2 的 1.6.1 修改版（下面 v6.x 各节的历史说明仍对应 1.6.1 源码）。
- **v6.2 及更早**：在上游 **1.6.1** 的源码上补鸿蒙（HarmonyOS）安装包，外加鸿蒙侧修复；除下面列出的改动外，源码与上游一致。

## 原作者与许可

- 原作者：**ccch1mneyyy** · 仓库：<https://github.com/ccch1mneyyy/dsh-Go>
- 许可证：**AGPL-3.0**（见 [LICENSE](LICENSE)、[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)）。本仓库的修改同样以 AGPL-3.0 发布。

## 版本对应

| 项 | 值 |
|---|---|
| 本仓库版本 | **v7.0**（2026-12-26）· 上一版 `v6.2`（2026-12-02，1.6.1） |
| 应用版本 | **2.3.0**（上游 `v2.3.0` 官方鸿蒙 HAP + 修补） |
| 上游最新 | 鸿蒙：`v2.3.0`（`v2.3.2` / `v2.3.3` 是 Android 紧急修复，release 注明鸿蒙继续用 2.3.0） |
| 应用包名 | `com.ztiehan.dshapp`（由上游 `ccchimneyyy.dsh.go` 等长改名，18 字符） |
| 软件包 | **已发 Release**：[`v7.0`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v7.0) 里的 `dsh-go-v7.0-unsigned.hap` · `169,784,048` 字节 · sha256 `A424C9B6CD10325C83E857D024C71F27A95C71F2886A6700135DF1162220C87B`（本机调试证书签名版 `169,873,918` 字节 · sha256 `91AA4C4D42AC3EF5BBF3794BEFB6BE5C759CA5E17F9FA7CFA48162A1F33A7708`） |
| 包内版本号 | `module.json` 里 `versionName 2.3.0` / `versionCode 1`（v6.x 为 `1.6.1` / `10604`，更早见下面第 4 条） |
| 运行时版本 | `ohos-83e46477c327d4a816295b04`（官方 2.3.0 的 `ohos-ac2b3ed5b8320ebcee99c12b` + 图片附件回退补丁） |
| 历史版本 | [`v6.2`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v6.2)：124,864,095 字节 · sha256 `F625F1569C58C26CC4C28205B8F31D45CD09CF25B72C8BC63C854AFC3C1FA33F`（1.6.1 / 10604）<br>[`v6.1`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v6.1)：124,861,990 字节 · sha256 `6A83078E53423FFFEF39A483E4C29A0DBC7F66B5965261507266874C9C5A74CF`<br>[`v5.1`](https://github.com/2676368593/dsh-go-ohos-v4)（1.5.0，未打 tag）：122,439,387 字节 · sha256 `6467EFEBE959C0BE61A7A5DCD72C559ABA01C803088B565B055814208FC90E0D`<br>[`v5.0`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v5.0)：122,426,017 字节 · sha256 `95DA359F97BF913BEB0A91B55F87CF330C46DC807480077D84B6B46C9EF7B455`<br>[`v4.2`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4.2)：122,353,063 字节 · sha256 `C788EDD8EF95A089724A65A88286D4F3480B6FEB626495158B7CB8C3D0D9223A`<br>[`v4.1`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4.1)：122,314,571 字节 · sha256 `8A133F85BBA6314704ABBC98AB9783D7F721D226AADBFB58B38FB7BD54B05A49`<br>[`v4`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4)：122,310,571 字节 · sha256 `9EEBD55347A8737E97A00A7601CF565F002F42EEFCD498417E58206B62950412` |
| 签名 | **未签名**：安装前自己签（调试或发布证书都行），命令见下 |

**仓库只发未签名包**，签名材料不进仓库。

- **v7.0** 的包 = 上游官方 `dsh-go-2.3.0-ohos-unsigned.hap` + [`ohos-patches/2.3.0/`](ohos-patches/2.3.0/README.md) 三个脚本的产物（改包名 / runtime 附件回退 / abc 冒号化），不经过本仓库的 `ohos-compile` 流水线；结果确定性，可复现出同一个 sha256。
- **v6.2 及更早**：HAP 里的 Dart 侧由仓库自带的 `ohos-compile` 流水线在 macOS 上编出 `app.so` + `flutter_assets`，替换进基线包；`.github/workflows/` 就是流水线本体。`v6.1` = 上游 `1.6.1` 编出的 Dart 产物 + `v9` 重编过的 ArkTS（`ets/modules.abc` / `ets/widgets.abc`）+ 基线包里的原生库与引擎 runtime。

签名（用 DevEco 自带的 `hap-sign-tool.jar`，把尖括号换成自己的证书、profile 和口令）：

```powershell
$java = "<DevEco>\jbr\bin\java.exe"
$jar  = "<HarmonyOS SDK>\toolchains\lib\hap-sign-tool.jar"
& $java -jar $jar sign-app -keyAlias "<alias>" -signAlg "SHA256withECDSA" -mode "localSign" `
  -appCertFile "<cert>.cer" -profileFile "<profile>.p7b" `
  -inFile "dsh-go-v7.0-unsigned.hap" -outFile "dsh-go-v7.0-signed.hap" `
  -keystoreFile "<key>.p12" -keyPwd "<pwd>" -keystorePwd "<pwd>" -profileSigned "1"
```

## v7.0（2.3.0）改了什么

基础是上游官方 `dsh-go-2.3.0-ohos-unsigned.hap`（`167,594,318` 字节 · sha256 `37F76C8C0F56A4AD64DD72A3639AA8DB241C9DFD94FB362ED0CDBD8BC6A997B0`；2.3.0 的新功能见上游 [v2.3.0 Release](https://github.com/ccch1mneyyy/dsh-Go/releases/tag/v2.3.0)）。本仓库只做下面三件产物级修补，脚本与完整复现步骤在 [`ohos-patches/2.3.0/`](ohos-patches/2.3.0/README.md)，能复现出与 Release 资产相同的 sha256。

### 1. 等长改包名 `ccchimneyyy.dsh.go` → `com.ztiehan.dshapp`

- 18 字符等长替换 357 处：`module.json` 1、`pack.info` 1、`resources/base/profile/shortcuts_config.json` 2、`ets/modules.abc` 350、`ets/widgets.abc` 3；两个 abc 重算头部 adler32 checksum。
- 原因：调试/发布 Profile 的包名必须和包一致，第三方拿不到 `ccchimneyyy.dsh.go` 的 Profile；abc 里包名编进了模块记录名，长度变化 1 字节后面字符串表偏移会全部失效，所以必须等长。

### 2. 图片附件发送失败 → runtime 加 JS 回退（[#4469](https://github.com/ccch1mneyyy/dsh-Go/issues/4469) / [#4304](https://github.com/ccch1mneyyy/dsh-Go/issues/4304) / [#2992](https://github.com/ccch1mneyyy/dsh-Go/issues/2992)）

- **现象**：2.3.0 本机引擎里发图片附件报「发送失败：这个附件发不了」（`session/attachment-invalid`，reason `INVALID_IMAGE` 或 `ATTACHMENT_WRITE_FAILED`），文档类附件正常。
- **原因**：官方 HAP 已带 `libs/arm64-v8a/libdsh_image_codec.so`，组件能加载、identity 校验通过，但在 HarmonyOS 7 真机上 `inspect()/detect()/encode()` 对合法 PNG/JPEG 失败；`@deepseek-ai/dsh-attachment-local` 的 openharmony 分支只走这个原生组件，没有 sharp 回退。
- **改动**（`runtime.zip` → `files/node_modules/@deepseek-ai/dsh-attachment-local/lib/index.js`）：
  - 顶部加无依赖的图片头解析 `__jsImageFacts` / `__jsDetectFacts`（PNG / JPEG / GIF / WebP，按 limits 校验像素总数与边长）；
  - `probeImage` / `detectImage` 先调原生，失败回退 JS 头解析；
  - `normalizeImage` / `createRequestImage` 原生 encode 失败时**原字节直通**（后者仅在 ≤ `target.maxImageBytes` 时直通，否则抛 `IMAGE_REQUEST_TOO_LARGE`）；
  - 同步改 `manifest.json` 里该文件的 sha256/size，并把 `runtimeVersion` 从 `ohos-ac2b3ed5b8320ebcee99c12b` 改为 **`ohos-83e46477c327d4a816295b04`**；升级后首次启动会自动「正在更新运行环境」（对话和文件保留）。
- **代价**：图片不再重编码 / 降采样 / 转 sRGB / 清 EXIF，原图字节直传（更费 token；超过请求字节上限的大图仍会报错）。

### 3. 扫码不可用 → `ets/modules.abc` 的 7 处 HMS 模块名改冒号（[#4470](https://github.com/ccch1mneyyy/dsh-Go/issues/4470) / [#3799](https://github.com/ccch1mneyyy/dsh-Go/issues/3799) / [#3843](https://github.com/ccch1mneyyy/dsh-Go/issues/3843)）

- **现象**：远程主机 → 扫一扫连接电脑 → 扫码配对电脑 → 点「扫码」只报「二维码识别器不可用」，拉不起系统扫码页。
- **原因**：官方 HAP（`--hms-stubs` 编译）的 `ets/modules.abc` 里 7 个 HMS Kit 模块请求仍是旧点号形态（`@hms.core.scan.scanBarcode` 等），HarmonyOS 7 运行时按 `@hms:` 解析；`HmsScanKit` 的 import 抛 `Cannot find module` 被 `loadScanKit()` 的 catch 吞掉。
- **改动**：7 处 `@hms.` 等长改为 `@hms:`（只改 7 个 `.` 字节，文件长度不变），重算 abc 头部 adler32（`758b2e02` → `4c672e56`）。
- 这 7 个模块属于 ScanKit（`scanBarcode` / `scanCore`）、ShareKit、CoreSpeechKit（`speechRecognizer` / `textToSpeech`）、PDFKit、AppGallery；扫码已实测能拉起系统扫码页，其余 4 个 Kit 只验证了模块名改对，没逐个做功能验证。

> 2.0.0 的「启动引擎就闪退」（small-icu `Intl.Segmenter.segment()` SIGSEGV，[#3704](https://github.com/ccch1mneyyy/dsh-Go/issues/3704)）在 2.3.0 已由上游修好：`runtime/ohos/preload.mjs` 会 `import('./intl-segmenter.mjs')` 做纯 JS 回退；v7.0 不再需要 2.0.0 时的 preload 补丁，升级时旧的补丁运行时会随「更新运行环境」被官方运行时替换。

### v7.0 测试机型

| 机型 | 系统 | API | 实测 |
|---|---|---|---|
| HUAWEI Pura X View（`VOL-AL00`，`192.168.1.185` 无线调试） | HarmonyOS 7.0.0.115（SP10C00E100R5P6） | 26 | 覆盖安装 2.3.0 成功（`versionName 2.3.0` / `versionCode 1`）；首次启动自动更新运行环境，引擎连接、模型列表 loaded 2 model(s) 后不再闪退；相册截图发送不再报 `attachment-invalid`、会话正常继续；扫码拉起系统扫码页（相机预览正常，`com.huawei.hms.scanservice` 被拉起），退出后回 App 正常 |

- 本机装的是同一份 v7.0 包用本机调试证书签名后的版本（`169,873,918` 字节 / `91AA4C4D…7708`），与未签名包只差签名块；运行时、abc、原生库逐字节相同。
- 图片附件的 JS 头解析在主机 Node 上用真实 JPEG / PNG / WebP / GIF 测过格式、宽高、非法数据拒绝与 limits 校验。
- 扫码只实测到能拉起系统扫码页，未对着真实配对二维码跑完整配对（需要电脑端生成配对码）。

## 侧载安装

### 需要的环境

| 项 | 要求 |
|---|---|
| 设备 | HarmonyOS 7（API **26**）及以上；打开「开发者模式」，并开启 USB 调试或无线调试。为什么卡在 API 26，见下面的「系统版本 ≠ API level」 |
| 电脑 | Windows / macOS / Linux 都行，装 [DevEco Studio](https://developer.huawei.com/consumer/cn/deveco-studio/)（含 HarmonyOS SDK 26），里面自带 `hdc` 和 `hap-sign-tool.jar` |
| 签名工具 | `<DevEco>/jbr/bin/java.exe` + `<HarmonyOS SDK>/toolchains/lib/hap-sign-tool.jar` |
| 账号 | **华为开发者联盟账号**（已实名），在 [AppGallery Connect](https://developer.huawei.com/consumer/cn/service/josp/agc/index.html) 建一个应用，包名必须和包一致：`com.ztiehan.dshapp` |
| 证书 | 调试证书：`.cer` + `.p12`（密钥库，带口令）+ `.p7b`（Profile）。Profile 决定了这个包能被哪些设备装 |
| 磁盘 | 安装包约 162 MB（v7.0；v6.x 约 119 MB）；装完还要解运行时缓存，设备上建议留 1 GB 以上 |

> **调试 Profile 只认登记过的机器。** 换设备或换账号，要在 AGC 里把新设备的 UDID 加进 Profile 并重新下载 `.p7b`，再用它重新签名；否则装的时候报 `9568329 verify signature failed`。包名也不能和 Profile 里的不一致。

### 系统版本 ≠ API level

鸿蒙每个系统版本自带一个 **API level**（官方写法是 `6.0.0(20)` 这种，括号里就是 API level）。HAP 的 `module.json` 把 `minAPIVersion` / `targetAPIVersion` 写死了，装到低于 `minAPIVersion` 的设备上会被系统直接拒，报 `9568297 older sdk version` —— 这时跟签名、包本身都没关系，就是系统太旧。

| HarmonyOS | API level |
|---|---|
| 5.0.x | 12 ~ 17（官方表里 5.0.4=16、5.0.5=17） |
| 6.0.x | 20 ~ 22 |
| 6.1.x | 23 ~ 24 |
| 7.0 | 26 |

完整对照以官方《[所有 HarmonyOS 版本](https://developer.huawei.com/consumer/cn/doc/harmonyos-releases/overview-allversion)》为准。**本仓库的包是 `minAPIVersion 26 / targetAPIVersion 26`**（HarmonyOS 7 的 SDK 编的），所以只能装 API 26 及以上；两台测试机 `const.ohos.apiversion` 都是 26。

实测过一次这件事：同一台 MatePad 升到 HarmonyOS 7 之前 `const.ohos.apiversion` 报 **24**，那时装这个包就是 `9568297`；升到 7.0.0.111（API 26）后才装进去。

查两边版本：

```bash
# 设备在哪个 API
hdc -t <设备> shell param get const.ohos.apiversion
hdc -t <设备> shell param get const.product.software.version   # 具体系统版本号

# 包要求哪个 API（解压看 module.json；Windows 用 7z/资源管理器打开也行）
unzip -p dsh-go-v7.0-unsigned.hap module.json | grep -iE '"minAPIVersion"|"targetAPIVersion"'
```

想在更低的鸿蒙版本上跑，得用对应版本的 HarmonyOS SDK 和 oh-flutter 重新编整个包（`compileSdkVersion`、`targetAPIVersion` 一起降），改签名解决不了；本仓库没有做这件事，只发了 API 26 的包。

### 步骤

1. 从本仓库 Release 下载未签名包（当前 `v7.0` 为 `dsh-go-v7.0-unsigned.hap`；v6.x 历史版本见各 Release 与本机 `v50/`、`v60/`）。
2. 按上一节的命令签名，得到 `dsh-go-v7.0-signed.hap`。
3. 连设备：无线调试用 `hdc tconn <ip>:<port>`（端口在设备的「无线调试」页），USB 直连不用；`hdc list targets` 能看到设备即可。
4. 安装：`hdc -t <设备> install -r dsh-go-v7.0-signed.hap`
5. 启动：`hdc -t <设备> shell aa start -a EntryAbility -b com.ztiehan.dshapp`
6. 卸载：`hdc -t <设备> uninstall com.ztiehan.dshapp`

从源码自己构建的话，也可以在 DevEco Studio 里登录华为账号、`File > Project Structure > Signing Configs` 用自动签名，然后直接 Run 到设备，不必手写上面的命令。

### 常见报错

| 报错 | 原因 / 处理 |
|---|---|
| `9568329 verify signature failed` | 包名和 Profile 不一致，或这台设备没登记进 Profile |
| `9568297 older sdk version` | 设备低于 API 26（HarmonyOS 7），先升系统 |
| `The device screen is locked during the application launch` | 启动时锁屏了；开发者模式下不能自动解锁，解锁屏幕再 `aa start` |
| 装完打不开 / 闪退 | `hdc shell hilog -x` 看 `LastFatalMessage`；签名对但包和系统版本不匹配时也会这样 |
| `hdc` 找不到设备 | 换线/换口，或 `hdc kill` 后重连；无线调试的端口每次开启都会变 |

---

> **以下是 v6.2（上游 1.6.1 源码）及更早的历史说明**：`横屏侧栏`、`跟上上游 1.6.1`、`我们在上游之上做的`、`安装包额外包含`、`测试机型（v6.x）` 各节描述的是 1.6.1 源码树和旧包，**v7.0（2.3.0 官方 HAP 修补）不含这些源码改动**；v7.0 的改动与测试见上面。

## 横屏侧栏（v6.2 新增）

设置 › 界面 › 布局 › **横屏侧栏**（默认关）。开了以后，窗口宽度 ≥600 就按平板的骨架走：

| 窗口 | 关（默认） | 开 |
|---|---|---|
| 手机竖着 440×744 | 单栏 | 单栏（宽度不够，开关不生效） |
| 手机横着 744×440（Pura X View 实测） | 单栏 | **左侧会话列表 280 常驻 + 对话撑满其余、内容居中**；「对话详情」仍按 sheet 弹出，不占栏目 |
| 平板 1120×736 及以上 | 平板原有布局（rail/侧栏 + 对话 + 信息栏） | 不变 |

![横屏侧栏：左边会话列表常驻，右边对话居中](docs/assets/harmony-landscape-v6.2.jpg)

- 原来「矮窗口一律当手机」的规则只在没开这个开关时生效，所以竖着拿不受影响。
- 窄窗口的列表比平板上窄一点（280 而不是 320），因为 744 里系统内边距会吃掉约 88dp；列表留不下 320 给对话时自动退回图标栏（rail）。
- 实现：`AdaptiveLayout.resolve` 加 `threeColumns` 参数（这个开关最早想做三栏，所以 id 还叫 three-columns）与 `narrowSidebarWidth` / `narrowChatMin`；`AdaptiveLayout` 带上 `sidebarWidth`；偏好存 `layout_three_columns`；界面页那一行进设置索引（`Spots.threeColumns`），设置搜索能搜到。
- 测试：`app/test/shell/adaptive/adaptive_layout_test.dart` 里一组 5 条（744×440 常驻列表、关着仍单栏、竖屏不展开、放不下时退回 rail、宽窗口不受影响）；界面页金图 `interface_dark/light` 由 goldens 流水线重渲。

## 跟上上游 1.6.1

上游 1.6.1 只发了 Android 包，鸿蒙包由这里用它的源码自己编。这一版跨了两个上游版本（我们上一版跟的是 1.5.0）：**1.6.0** 是满月纪念版，改动很大；**1.6.1** 只修了启动动画。完整文案见上游 `docs/changelog.md` 与 `v1.6.0` / `v1.6.1` 的 Release。

### 1.6.0（11-30）

**新功能**

- **满月纪念**：更新后弹一次感谢和求 Star 的小卡片（只弹一次，12 月 14 日后不再出现）。
- **声音与触感**：震动和界面音效重做，发送、回复完成、等你确认、提问、出错、开关、长按、删除各有自己的震动节奏和提示音，回复输出时有轻微的纹理震动；跟随系统的触摸反馈和静音设置。设置 → 界面 → 声音与触感 可以分别关掉。
- **小鲸鱼启动动画**：默认启动画面换成约 4 秒的小动画（鲸尾跳水、座头鲸跃出喷水、DSH Go 从水面冒出），轻点屏幕随时跳过；开了「减少动画」时只显示静止图标。
- **视频壁纸，启动视频带声音**：可选 30 MB 以内的 MP4 当壁纸（鸿蒙暂不支持），循环播放、默认静音、后台暂停；自定义启动视频可以打开「播放声音」。
- **从本地导入插件**：Android 上可以选 `npm pack` 打出来的 `.tgz` 插件包安装。

**修复**

- **侧栏 PR 行认对分支**：查 upstream、origin 和推送远端，开着的 PR 优先；状态换成小图标，检查默认只列没通过的。
- **鸿蒙**：修复图像编解码库的构建配方（`runtime/ohos/image/` 的 `CMakeLists.txt` / `verify-build.py` 与配套文档；只是构建配方，编译产物本身不进本包，见下面的「安装包额外包含」）。

### 1.6.1（12-01）

**修复**

- **启动动画播完自己进入 App**：1.6.0 的启动动画播完后会停在最后一帧，要点一下屏幕才进去；现在播完就自动进入。设了视频壁纸也一样，开屏期间壁纸视频不播放、不出声，进入 App 后再开始播。

上游对这一版的说明是「用完整的 App 在自动测试里走过冷启动，尚未在真机上验证」——本仓库在 MatePad 上补了这次真机验证，见下面的「测试机型」。

### 鸿蒙上能用 / 不能用

| 1.6.x 的东西 | 鸿蒙上 |
|---|---|
| 鲸鱼启动动画、1.6.1 播完自动进入 | **能用**，且已在平板上真机验证 |
| 满月纪念卡片 | 能用（Dart 侧） |
| 声音与触感 | **只有震动，没有提示音**：鸿蒙没有 `dsh/feel` 原生通道（`app/android/.../feel/FeelPlugin.kt`、`app/ios/Runner/FeelChannel.swift` 都是各自平台的），`app/lib/feel/feel.dart` 走的是 Flutter 自带的 `HapticFeedback` 兜底 |
| 视频壁纸 | **不支持**（上游 1.6.0 的说明里就写了「鸿蒙暂不支持」） |
| 从本地导入插件（`.tgz`） | 仅 Android |
| 侧栏 PR 行 | 能用（Dart 侧，1.5.0 带进来的） |

## 我们在上游之上做的

### 1. 引擎失败卡片阈值 · `app/lib/ui/safe_mode/engine_failure_card.dart`

- **现象**：App 被系统回收或强杀过一次后，再打开时恢复卡片常驻，盖住空闲界面。
- **原因**：`boot.json` 留下 `kind=killed` + `causeUnknown` 的失败记录；自启动关闭时没有流程会清掉它，而旧规则是「有 failure 且引擎空闲」就出卡片。
- **改动**：这类一次性的不干净退出要连续两次（`strikes >= 2`）才出卡片，阈值与 `EngineControl.shouldAutoStart` 一致；`launchFailed`、`crashedEarly` 等真实启动失败仍立即出卡片，安全模式里没起来的记录也照旧立即出（用户得看到「正常启动」那个入口）。上游 `app/test/engine/harmony_reset_test.dart` 断言过「一次就出卡片」，已按新规则改成「第一次不出、第二次出」。

### 2. 伙伴 / 主题 / 宠物 / 投稿的导入走 `dsh/attachment-files`

- **现象**：鸿蒙上在伙伴小屋、主题、宠物、创意工坊投稿里挑 zip，选完就打不开，导入直接失败。
- **原因**：这几处自己调 `FilePicker.pickFile()`，而鸿蒙侧的 file_picker fork 交回来的是 document URI（`file://docs/...`），不是能直接读的绝对路径；聊天的附件早就改走 `dsh/attachment-files` 通道了，导入没跟上。
- **改动**：新增 `app/lib/state/import_file.dart`（`copyPickedImportFile`），鸿蒙上经 `OhosAttachmentFiles` 通道把选中文件复制到调用方给的临时路径，再交给各自的校验器；Android / iOS 仍走 file_picker。四种导入的错误文案保持不变（太大 / 打不开），单次读取上限按通道的 200 MB / 400 MB 夹住。
- **投稿那条的细节（v6.1 修）**：通道要先给出目标路径，所以临时文件在挑文件之前就分配好了；原来 `workshop_publish_form.dart` 的 catch 用 `copy == null` 判断「还没拿到文件」，于是**选文件失败会被当成压缩包损坏**报出来。现在用 `fileInHand` 记录文件是否真的到手：选择器打不开仍报「没能读写手机上的文件。」，`stage()` 失败照旧按 `WorkshopException` 的 code 报。上游 `app/test/ui/workshop/workshop_publish_test.dart` 里「ZIP picker is usable while sources load and can be retried after a picker error」断言的就是这件事（第一版打包时 CI 的 Flutter 1 分片就是在这里红的）。

### 3. 扫码 / 语音 / 分享 在鸿蒙 7 上不可用 · 重编 ArkTS（源码不动）

- **现象**：远程主机里点「扫码」只有一句「二维码识别器不可用」，语音和分享也跟着废掉。
- **原因**：HAP 内 `ets/modules.abc` 里 HMS kit 的模块请求是老写法 `@hms.core.scan.scanBarcode`（点号），HarmonyOS 7 运行时按 `@hms:core.scan.scanBarcode`（冒号，和 `@ohos:file.fs` 同一种形态）注册，于是加载即 `ReferenceError`，被 `loadScanKit()` 的 catch 吞掉。
- **改动**：用 HarmonyOS 7 的 SDK 重编 ArkTS，只换 `ets/modules.abc` / `ets/widgets.abc`；重打 HAP 时保留原条目的 `compress_type`（`runtime.zip` 与 `*.abc` 必须 STORED）。源码一行没改，所以 `@kit.ScanKit` 之类的写法调整是无效的。

为什么这一个字符会波及语音、分享，以及排查用的对照实验，单独记在 [ohos-hms-record.md](ohos-hms-record.md)。

### 4. HAP 的 `module.json` 版本号（v6.1 起）

- **现象**：装上后系统「应用信息」里一直显示 **1.4.0**，跟 App 内的「关于」不一致（App 内显示的是 Dart 侧的 `AppInfo.version`）。
- **原因**：基线 HAP 来自 `v9`，它那份 `module.json` 是 1.4.0 编的；换 Dart 产物只换 `libapp.so` 和 `flutter_assets`，不会动清单。
- **改动**：v6.1 起在签名前把 `module.json` 的 `app.versionName` / `app.versionCode` 改成 `1.6.1` / `10601`（`tooling/ohos/patch-hap-manifest.py`）。装上后系统与应用内一致；`minAPIVersion` / `targetAPIVersion` 仍是 26，不受影响。

> 桌宠冷启动那条**不在**这里：上游 1.5.0 已经自己修好（`app/lib/pets/pet_prefs.dart` 的 `_readDouble`），本仓库撤掉了自己那份补丁，用上游的实现。

## 安装包额外包含（v6.x，源码在 `ohos-patches/`）

> 下面是 v6.x（1.6.1 基线）包里的附加补丁。v7.0 用官方 2.3.0 HAP，包内已自带 `libdsh_image_codec.so` 等原生库，**不再使用这些旧补丁**；v7.0 的补丁在 [`ohos-patches/2.3.0/`](ohos-patches/2.3.0/README.md)。

| 补丁 | 作用 |
|---|---|
| `ohos-patches/native/dsh-image-codec/` | 自建 Node-API 插件 `libdsh_image_codec.so`：发图/看图用系统 `OH_ImageSourceNative_*` 解码，按质量梯度编码 |
| `ohos-patches/attach-local-index-fixed.js` | `@deepseek-ai/dsh-attachment-local` 的目录同步容错补丁，替换运行目录里同名 `lib/index.js` |

上游发布包的 `libs/arm64-v8a/` 缺 `libdsh_image_codec.so`、`libdsh_python.so`、`libdsh_workspace_grants.so` 三个原生库；本版 HAP 补了图片编解码这一个。

## 测试机型（v6.x）

| 机型 | 系统 | API | v6.1 实测 | v6.2 实测 |
|---|---|---|---|---|
| HUAWEI MatePad 11.5"S（`TGR-W10`，`192.168.1.73:44939`） | HarmonyOS 7.0.0.111（SP18C00E111R2P2） | 26 | 覆盖安装成功；冷启动：系统启动页 → **鲸鱼动画** → 图标 + `DSH Go` → **约 5.5 秒自动进首页**（1.6.1 的修复）；`设置 → 关于` 显示 `1.6.1 (10601)`；无 FATAL | 覆盖安装成功，`versionName 1.6.1` / `versionCode 10604`；竖屏进首页，引导与聊天正常（三栏布局开关默认关，竖屏本来就单栏） |
| HUAWEI Pura X View（`VOL-AL00`，`192.168.1.185:45127`） | HarmonyOS 7.0.0.115（SP10C00E100R5P6） | 26 | 覆盖安装成功（`1.6.1` / `10601`）；冷启动**鲸鱼动画 → 约 5.5 秒自动进首页**；无 FATAL | 覆盖安装成功（`1.6.1` / `10604`）；**横过来 744×440：左侧会话列表 280 常驻 + 对话撑满、内容居中**（见上面的实拍） |

横屏侧栏的验证：手机横过来是 744×440（渲染 2232×1320、DPR 3）。**踩到一个坑**：横屏时左右内边距被算成各 220dp，内容只剩 304dp，侧栏永远判「放不下」，所以第一版只出到图标栏。根因是 `MirroredSideInsets` 把 `displayFeatures` 里的挖孔一律当成「从某一侧伸进来」——

- 系统里这颗挖孔是 `[624, 42, 70, 70]` px（`DisplayManagerService`），DPR 3；
- Flutter 的 `displayFeatures` 给的是逻辑像素，而且 oh-flutter 传的是**竖屏坐标**（208..231dp），横过来后这颗洞并不贴窗口边缘；
- 旧规则算出 231dp，镜像到两侧后吃掉 220dp。

现在只有**贴窗口边缘的挖孔**才占内边距（另加 48dp 上限兜底）。修完 744 宽里 `侧栏 280 + 对话 464`，真机实拍见上面的 [docs/assets/harmony-landscape-v6.2.jpg](docs/assets/harmony-landscape-v6.2.jpg)。


冷启动截帧存在本机 `v61/`：平板 `tablet-v61b-launch-1..6.jpeg`、手机 `phone-v61b-launch-1..5.jpeg`（都是 1.3 秒一帧）。两台上第 1 帧是系统启动页，第 2 帧鲸鱼跃出，第 3 帧图标 + `DSH Go`，第 4 帧起已经是首页。

> 上游 1.6.1 的 Release 只写了「自动测试里走过冷启动」；上面这几行是鸿蒙包在这台平板上的真机结果，也是本仓库这一版唯一新增的验证。

## 分支

| 分支 | 内容 |
|---|---|
| `main` | v7.0：上游 `2.3.0` 官方鸿蒙 HAP + [`ohos-patches/2.3.0/`](ohos-patches/2.3.0/README.md) 三处产物级修补；源码树仍是 v6.2 的 1.6.1 修改版 |
| `ohos/1.6.1` | 跟随上游时的工作分支（`03da7f9`）；内容已快进合进 `main`，可删 |
| `wip/notify-pet` | 通知栏宠物实验（常驻工作状态通知带宠物图、完成通知），**未验证**：打包后启动崩溃，勿用于日常 |

## 构建与继续开发

```bash
git clone --depth 1 https://github.com/2676368593/dsh-go-ohos-v4
cd dsh-go-ohos-v4
```

- 鸿蒙工程构建见 [`app/ohos/README.md`](app/ohos/README.md)；Dart AOT 需要 macOS 工具链（与上游相同）。push 到 `main` 或 `ohos/**` 会跑 `.github/workflows/ohos-compile.yml` 编出 `app.so` + `flutter_assets`（artifact `ohos-aot-<sha>`）。
- **v7.0 不走上面的 AOT 流水线**：直接对上游 `v2.3.0` 官方 HAP 跑 [`ohos-patches/2.3.0/`](ohos-patches/2.3.0/README.md) 里的三个脚本（`rename_bundle.py` → `patch_attach_230.py` → `patch_scan_230.py`），再签名即可；脚本可确定性复现 Release 资产的 sha256。
- 换包：把 `ohos-aot` 解压后，用 `python3 tooling/ohos/repack-aot.py <ohos-aot 目录> <基线.hap> <out.hap>` 换进基线 HAP（只换 `libs/arm64-v8a/libapp.so` 与 `resources/rawfile/flutter_assets/**`，`flutter_assets` 整目录同步，1.6.0 新加的声音与鲸鱼素材会一并进包），再 `python3 tooling/ohos/patch-hap-manifest.py <in.hap> <out.hap> 1.6.1 10601` 改清单版本，最后签名。
- 发出去的 v6.2 包用的是 `main` 上 `85d11eea` 编出的 Dart 产物（artifact `ohos-aot-85d11eea…`）。
- v6.1 用的是 `a1ed03fa`（`03da7f9` 的第一版被 CI 的 Flutter 1 分片拦下，就是上面第 3 节的投稿选文件那条）。
- 跟随上游：`git remote add upstream https://github.com/ccch1mneyyy/dsh-Go && git fetch upstream`。本仓库与上游历史独立，改动按补丁方式合并（v6.1 就是这么做的：整体换成上游 `f990e069` 的树，再套回上面那几处修改；v7.0 尚未把 2.3.0 源码同步进来）。
- 上游仓库不收外部 PR，问题走 issue；这里的修复同样适合按上游 issue 格式反馈。
