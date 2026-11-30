# DSH Go · 鸿蒙侧构建 v4.2

本仓库是上游 [dsh-Go](https://github.com/ccch1mneyyy/dsh-Go) 的**修改版**，面向 HarmonyOS（OHOS）侧的构建与缺陷修复。除下列改动外，源码与上游一致。

## 原作者与许可

- 原作者：**ccch1mneyyy** · 仓库：<https://github.com/ccch1mneyyy/dsh-Go>
- 许可证：**AGPL-3.0**（见 [LICENSE](LICENSE)、[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)）。本仓库的修改同样以 AGPL-3.0 发布。

## 版本对应

| 项 | 值 |
|---|---|
| 本仓库版本 | **v4.2**（2026-11-30）· 上一版 `v4.1` |
| 应用版本 | 1.4.1（基于上游 `85fb94a`） |
| 上游最新 | `v1.5.0`（`f1e8321`，2026-11-29）· 本仓库还没 rebase 过去 |
| 应用包名 | `com.ztiehan.dshapp` |
| 软件包 | [`dsh-go-v4.2-unsigned.hap`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4.2) · 122,353,063 字节 · sha256 `C788EDD8EF95A089724A65A88286D4F3480B6FEB626495158B7CB8C3D0D9223A` |
| 历史版本 | [`v4.1`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4.1)：122,314,571 字节 · sha256 `8A133F85BBA6314704ABBC98AB9783D7F721D226AADBFB58B38FB7BD54B05A49`<br>[`v4`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4)：122,310,571 字节 · sha256 `9EEBD55347A8737E97A00A7601CF565F002F42EEFCD498417E58206B62950412` |
| 签名 | **未签名**：安装前自己签（调试或发布证书都行），命令见下 |

HAP 里的 Dart 侧由仓库自带的 `ohos-compile` 流水线在 macOS 上编出 `app.so` + `flutter_assets`，替换进基线包；`.github/workflows/` 就是流水线本体。**仓库只发未签名包**，签名材料不进仓库。

> `v4.2` = 新 Dart（`f378a18`，含下面第 2 条的安全模式修复）+ `v9` 重编过的 ArkTS（第 3 条，HMS 模块名已修）。`v4.1` 的包只含旧 ArkTS，扫码/语音/分享仍是坏的。

签名（用 DevEco 自带的 `hap-sign-tool.jar`，把尖括号换成自己的证书、profile 和口令）：

```powershell
$java = "<DevEco>\jbr\bin\java.exe"
$jar  = "<HarmonyOS SDK>\toolchains\lib\hap-sign-tool.jar"
& $java -jar $jar sign-app -keyAlias "<alias>" -signAlg "SHA256withECDSA" -mode "localSign" `
  -appCertFile "<cert>.cer" -profileFile "<profile>.p7b" `
  -inFile "dsh-go-v4.2-unsigned.hap" -outFile "dsh-go-v4.2-signed.hap" `
  -keystoreFile "<key>.p12" -keyPwd "<pwd>" -keystorePwd "<pwd>" -profileSigned "1"
```

## 侧载安装

### 需要的环境

| 项 | 要求 |
|---|---|
| 设备 | HarmonyOS 7（API **26**）及以上；打开「开发者模式」，并开启 USB 调试或无线调试。为什么卡在 API 26，见下面的「系统版本 ≠ API level」 |
| 电脑 | Windows / macOS / Linux 都行，装 [DevEco Studio](https://developer.huawei.com/consumer/cn/deveco-studio/)（含 HarmonyOS SDK 26），里面自带 `hdc` 和 `hap-sign-tool.jar` |
| 签名工具 | `<DevEco>/jbr/bin/java.exe` + `<HarmonyOS SDK>/toolchains/lib/hap-sign-tool.jar` |
| 账号 | **华为开发者联盟账号**（已实名），在 [AppGallery Connect](https://developer.huawei.com/consumer/cn/service/josp/agc/index.html) 建一个应用，包名必须和包一致：`com.ztiehan.dshapp` |
| 证书 | 调试证书：`.cer` + `.p12`（密钥库，带口令）+ `.p7b`（Profile）。Profile 决定了这个包能被哪些设备装 |
| 磁盘 | 安装包约 117 MB；装完还要解运行时缓存，设备上建议留 1 GB 以上 |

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
unzip -p dsh-go-v4.2-unsigned.hap module.json | grep -iE '"minAPIVersion"|"targetAPIVersion"'
```

想在更低的鸿蒙版本上跑，得用对应版本的 HarmonyOS SDK 和 oh-flutter 重新编整个包（`compileSdkVersion`、`targetAPIVersion` 一起降），改签名解决不了；本仓库没有做这件事，只发了 API 26 的包。

### 步骤

1. 从 Releases 下未签名包 `dsh-go-v4.2-unsigned.hap`（或历史版本 `v4.1` / `v4`）。
2. 按上一节的命令签名，得到 `dsh-go-v4.2-signed.hap`。
3. 连设备：无线调试用 `hdc tconn <ip>:<port>`（端口在设备的「无线调试」页），USB 直连不用；`hdc list targets` 能看到设备即可。
4. 安装：`hdc -t <设备> install -r dsh-go-v4.2-signed.hap`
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

## 改了什么

### 1. 桌宠冷启动总是回到内置宠物 · `app/lib/pets/pet_prefs.dart`

- **现象**：冷启动后桌宠永远是内置 Deepy，之前选的自定义宠物、自定义尺寸、缩放位置都不生效。
- **原因**：偏好里的 `pet.custom_height`、`pet.position` 可能是整数；`SharedPreferences.getDouble()` 内部 `as double?` 强转直接抛异常，整次 `PetPrefsController._load()` 落进 catch，只保留默认值。
- **改动**：新增 `_number()`，按 `num` 读数再 `toDouble()`，读不到才用默认值。选中的宠物、尺寸、缩放与位置在冷启动后保持不变。

### 2. 关掉自启动后空闲界面被「引擎没有正常退出」卡片盖住 · `app/lib/ui/safe_mode/engine_failure_card.dart`

- **现象**：App 被系统回收或强杀过一次后，再打开时恢复卡片常驻，盖住空闲界面。
- **原因**：`boot.json` 留下 `kind=killed` + `causeUnknown` 的失败记录；自启动关闭时没有流程会清掉它，而旧规则是「有 failure 且引擎空闲」就出卡片。
- **改动**：这类一次性的不干净退出要连续两次（`strikes >= 2`）才出卡片，阈值与 `EngineControl.shouldAutoStart` 一致；`launchFailed`、`crashedEarly` 等真实启动失败仍立即出卡片，安全模式里没起来的记录也照旧立即出（用户得看到「正常启动」那个入口）。

### 3. 扫码 / 语音 / 分享 在鸿蒙 7 上不可用 · 重编 ArkTS（源码不动）

- **现象**：远程主机里点「扫码」只有一句「二维码识别器不可用」，语音和分享也跟着废掉。
- **原因**：HAP 内 `ets/modules.abc` 里 HMS kit 的模块请求是老写法 `@hms.core.scan.scanBarcode`（点号），HarmonyOS 7 运行时按 `@hms:core.scan.scanBarcode`（冒号，和 `@ohos:file.fs` 同一种形态）注册，于是加载即 `ReferenceError`，被 `loadScanKit()` 的 catch 吞掉。
- **改动**：用 HarmonyOS 7 的 SDK 重编 ArkTS，只换 `ets/modules.abc` / `ets/widgets.abc`；重打 HAP 时保留原条目的 `compress_type`（`runtime.zip` 与 `*.abc` 必须 STORED）。源码一行没改，所以 `@kit.ScanKit` 之类的写法调整是无效的。

为什么这一个字符会波及语音、分享，以及排查用的对照实验，单独记在 [ohos-hms-record.md](ohos-hms-record.md)。

前两条改动落在 2 个源文件（28 增 6 删）加 1 个测试：上游 `app/test/engine/harmony_reset_test.dart` 断言过「一次就出卡片」的旧行为，已按新规则改成「第一次不出、第二次出」。这两处在上游 `2068c27` → `85fb94a` 之间没有变化，所以补丁原样成立；第 3 条不是源码改动，是编译产物。

## 安装包额外包含（上一版修复，源码在 `ohos-patches/`）

| 补丁 | 作用 |
|---|---|
| `ohos-patches/native/dsh-image-codec/` | 自建 Node-API 插件 `libdsh_image_codec.so`：发图/看图用系统 `OH_ImageSourceNative_*` 解码，按质量梯度编码 |
| `ohos-patches/attach-local-index-fixed.js` | `@deepseek-ai/dsh-attachment-local` 的目录同步容错补丁，替换运行目录里同名 `lib/index.js` |

上游发布包的 `libs/arm64-v8a/` 缺 `libdsh_image_codec.so`、`libdsh_python.so`、`libdsh_workspace_grants.so` 三个原生库；本版 HAP 补了图片编解码这一个。

## 测试机型

| 机型 | 系统 | API | v4.2 实测 |
|---|---|---|---|
| HUAWEI MatePad 11.5"S（`TGR-W10`） | HarmonyOS 7.0.0.111（SP18C00E111R2P2） | 26 | 扫码：点「扫码」拉起系统扫码页、相机预览正常（不再是红字）；`boot.json` 为 `strikes:1` + `killed`/原因未知，界面照常显示、无恢复卡片；自定义桌宠正常；引擎 `engineRun` |
| HUAWEI Pura X View（`VOL-AL00`） | HarmonyOS 7.0.0.115（SP10C00E100R5P6） | 26 | 覆盖安装成功；自定义桌宠（`user-kunkun`）冷启动即显示；`boot.json` 为 `strikes:1` + `killed`/原因未知但界面无卡片；引擎 `engineRun` |

发图（`DshImgCodec` 插件）沿用 `ohos-patches/` 里那套修复，v4 上已验证。语音的录音入口（麦克风授权弹窗）正常，HMS 相关报错为 0；分享与扫码同属那一族模块，随这次重编一起恢复。

上表实测装的是这份**未签名包 + 本机调试证书**签出来的版本；签名只往包里加签名块，不改变包内代码。

## 分支

| 分支 | 内容 |
|---|---|
| `main` | v4.2：上游 `85fb94a` + 三项修复（前两项源码，第三项重编 ArkTS） |
| `wip/notify-pet` | 通知栏宠物实验（常驻工作状态通知带宠物图、完成通知），**未验证**：打包后启动崩溃，勿用于日常 |

## 构建与继续开发

```bash
git clone --depth 1 https://github.com/2676368593/dsh-go-ohos-v4
cd dsh-go-ohos-v4
```

- 鸿蒙工程构建见 [`app/ohos/README.md`](app/ohos/README.md)；Dart AOT 需要 macOS 工具链（与上游相同）。push 到 `main` 会跑 `.github/workflows/ohos-compile.yml` 编出 `app.so` + `flutter_assets`（artifact `ohos-aot-<sha>`）。
- 跟随上游：`git remote add upstream https://github.com/ccch1mneyyy/dsh-Go && git fetch upstream`。本仓库与上游历史独立，改动按补丁方式合并（v4.1 就是这么做的：整体换成上游 `85fb94a` 的树，再套这两处补丁）。
- 上游仓库不收外部 PR，问题走 issue；这里的修复同样适合按上游 issue 格式反馈。
