# DSH Go · 鸿蒙侧构建 v5.1

本仓库是上游 [dsh-Go](https://github.com/ccch1mneyyy/dsh-Go) 的**修改版**：在上游 **1.5.0** 的源码上，补上游没有发的鸿蒙（HarmonyOS）安装包，外加鸿蒙侧修复。除下面列出的改动外，源码与上游一致。

## 原作者与许可

- 原作者：**ccch1mneyyy** · 仓库：<https://github.com/ccch1mneyyy/dsh-Go>
- 许可证：**AGPL-3.0**（见 [LICENSE](LICENSE)、[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)）。本仓库的修改同样以 AGPL-3.0 发布。

## 版本对应

| 项 | 值 |
|---|---|
| 本仓库版本 | **v5.1**（2026-11-30）· 上一版 `v5.0` |
| 应用版本 | **1.5.0**（上游 `v1.5.0` / `f1e8321`） |
| 上游最新 | `v1.5.0` · 已跟上 |
| 应用包名 | `com.ztiehan.dshapp` |
| 软件包 | **未发布**（v5.1 只在本机构建并装机验证）：未签名 `122,439,387` 字节 · sha256 `6467EFEBE959C0BE61A7A5DCD72C559ABA01C803088B565B055814208FC90E0D`；调试证书签名 `122,524,940` 字节 · sha256 `09E71922EF70E6D0822694CEA18FC31DD18599A3BB709DE8CBA96027E4393BAE` |
| 历史版本 | [`v5.0`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v5.0)：122,426,017 字节 · sha256 `95DA359F97BF913BEB0A91B55F87CF330C46DC807480077D84B6B46C9EF7B455`<br>[`v4.2`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4.2)：122,353,063 字节 · sha256 `C788EDD8EF95A089724A65A88286D4F3480B6FEB626495158B7CB8C3D0D9223A`<br>[`v4.1`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4.1)：122,314,571 字节 · sha256 `8A133F85BBA6314704ABBC98AB9783D7F721D226AADBFB58B38FB7BD54B05A49`<br>[`v4`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4)：122,310,571 字节 · sha256 `9EEBD55347A8737E97A00A7601CF565F002F42EEFCD498417E58206B62950412` |
| 签名 | **未签名**：安装前自己签（调试或发布证书都行），命令见下 |

HAP 里的 Dart 侧由仓库自带的 `ohos-compile` 流水线在 macOS 上编出 `app.so` + `flutter_assets`，替换进基线包；`.github/workflows/` 就是流水线本体。**仓库只发未签名包**，签名材料不进仓库。

> `v5.0` = 上游 1.5.0 的 Dart 产物 + `v9` 重编过的 ArkTS（`ets/modules.abc` / `ets/widgets.abc`）。1.5.0 没有改 `app/ohos/`，所以那份 abc 仍然适用。

签名（用 DevEco 自带的 `hap-sign-tool.jar`，把尖括号换成自己的证书、profile 和口令）：

```powershell
$java = "<DevEco>\jbr\bin\java.exe"
$jar  = "<HarmonyOS SDK>\toolchains\lib\hap-sign-tool.jar"
& $java -jar $jar sign-app -keyAlias "<alias>" -signAlg "SHA256withECDSA" -mode "localSign" `
  -appCertFile "<cert>.cer" -profileFile "<profile>.p7b" `
  -inFile "dsh-go-v5.0-unsigned.hap" -outFile "dsh-go-v5.0-signed.hap" `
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
unzip -p dsh-go-v5.0-unsigned.hap module.json | grep -iE '"minAPIVersion"|"targetAPIVersion"'
```

想在更低的鸿蒙版本上跑，得用对应版本的 HarmonyOS SDK 和 oh-flutter 重新编整个包（`compileSdkVersion`、`targetAPIVersion` 一起降），改签名解决不了；本仓库没有做这件事，只发了 API 26 的包。

### 步骤

1. 从 Releases 下未签名包 `dsh-go-v5.0-unsigned.hap`（或历史版本 `v4.2` / `v4.1` / `v4`）。
2. 按上一节的命令签名，得到 `dsh-go-v5.0-signed.hap`。
3. 连设备：无线调试用 `hdc tconn <ip>:<port>`（端口在设备的「无线调试」页），USB 直连不用；`hdc list targets` 能看到设备即可。
4. 安装：`hdc -t <设备> install -r dsh-go-v5.0-signed.hap`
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

## 跟上上游 1.5.0

上游 1.5.0 只发了 Android 包，鸿蒙包由这里用它的源码自己编。这一版上游带来的东西（完整文案见上游 `docs/changelog.md` 与 `v1.5.0` 的 Release）：

**新功能**

- **右侧栏信息页重做**：标题（点它重命名）、用时、步骤、改动文件、`tokens/秒`、上下文占用在最上面，数字点进对话详情对应页签；下面依次是工作区、模型、思考深度、权限、计划模式、Agent 预设、主机、DSH 版本（前四项可直接改）；按需出现进度、后台任务、子代理。对话详情有后台任务时多一个「后台」页签，顶栏状态行会写出还在跑的后台任务数。
- **追踪工作区的 PR**：工作区是 GitHub 仓库且当前分支有 PR 时，信息页多一行：编号、CI 通过几项、评审结论、圆点状态；点开能在 GitHub 打开；开着的 PR 列出每项检查（最多 100）、评审和能否合并。侧栏开着自动刷新，每轮结束立刻再查。公开仓库免登录，私有仓库可在这行登录（需要 `repo` 权限，令牌只存本机、只发给 GitHub）。
- **小屋里看聊天记录**：半屏或全屏展开，她不离场；完整模式下按聊天页样式显示 Markdown、图片和交互组件，回合留下的文件能直接打开；可按图片/文件、看屏吐槽筛选，也能搜索。
- **看屏吐槽说完整**：App 外看屏陪伴时，悬浮气泡显示完整吐槽，点开就是她说这句的那段对话，能接着回。
- **插件市场风险提示**：第一次进插件市场先说明第三方插件风险，确认后再进。

**改进**

- **跨屏选字**：长按选中后可上下滚动，手柄拖到边缘继续滚动，长段落能一次选完；选区和手柄换成玻璃质感。
- **内存和存储**：内存紧张时释放机器人头像的静帧缓存，离开图片预览后放掉整图解码；首次安装和更新引擎时运行时里整页的零不再占磁盘；朗读少一份整句拷贝。

**修复**

- **立即发送**：排队消息点「立即发送」会等主机真正空闲再发。
- **权限面板**：本机非安全模式下，新对话权限默认值显示正确，「设回工作区权限」按钮回来。
- **桌宠设置**：冷启动后保留自定义的宠物大小和位置。
- **看屏吐槽的记录**：吐槽记在她说话时的那段对话里；悬浮聊天框历史晚到时不会冲掉刚发的话。

## 我们在上游之上做的

### 1. 引擎失败卡片阈值 · `app/lib/ui/safe_mode/engine_failure_card.dart`

- **现象**：App 被系统回收或强杀过一次后，再打开时恢复卡片常驻，盖住空闲界面。
- **原因**：`boot.json` 留下 `kind=killed` + `causeUnknown` 的失败记录；自启动关闭时没有流程会清掉它，而旧规则是「有 failure 且引擎空闲」就出卡片。
- **改动**：这类一次性的不干净退出要连续两次（`strikes >= 2`）才出卡片，阈值与 `EngineControl.shouldAutoStart` 一致；`launchFailed`、`crashedEarly` 等真实启动失败仍立即出卡片，安全模式里没起来的记录也照旧立即出（用户得看到「正常启动」那个入口）。上游 `app/test/engine/harmony_reset_test.dart` 断言过「一次就出卡片」，已按新规则改成「第一次不出、第二次出」。

### 2. 扫码 / 语音 / 分享 在鸿蒙 7 上不可用 · 重编 ArkTS（源码不动）

- **现象**：远程主机里点「扫码」只有一句「二维码识别器不可用」，语音和分享也跟着废掉。
- **原因**：HAP 内 `ets/modules.abc` 里 HMS kit 的模块请求是老写法 `@hms.core.scan.scanBarcode`（点号），HarmonyOS 7 运行时按 `@hms:core.scan.scanBarcode`（冒号，和 `@ohos:file.fs` 同一种形态）注册，于是加载即 `ReferenceError`，被 `loadScanKit()` 的 catch 吞掉。
- **改动**：用 HarmonyOS 7 的 SDK 重编 ArkTS，只换 `ets/modules.abc` / `ets/widgets.abc`；重打 HAP 时保留原条目的 `compress_type`（`runtime.zip` 与 `*.abc` 必须 STORED）。源码一行没改，所以 `@kit.ScanKit` 之类的写法调整是无效的。

为什么这一个字符会波及语音、分享，以及排查用的对照实验，单独记在 [ohos-hms-record.md](ohos-hms-record.md)。

> 桌宠冷启动那条**不在**这里：上游 1.5.0 已经自己修好（`app/lib/pets/pet_prefs.dart` 的 `_readDouble`），本仓库撤掉了自己那份补丁，用上游的实现。

## 安装包额外包含（源码在 `ohos-patches/`）

| 补丁 | 作用 |
|---|---|
| `ohos-patches/native/dsh-image-codec/` | 自建 Node-API 插件 `libdsh_image_codec.so`：发图/看图用系统 `OH_ImageSourceNative_*` 解码，按质量梯度编码 |
| `ohos-patches/attach-local-index-fixed.js` | `@deepseek-ai/dsh-attachment-local` 的目录同步容错补丁，替换运行目录里同名 `lib/index.js` |

上游发布包的 `libs/arm64-v8a/` 缺 `libdsh_image_codec.so`、`libdsh_python.so`、`libdsh_workspace_grants.so` 三个原生库；本版 HAP 补了图片编解码这一个。

## 测试机型

| 机型 | 系统 | API | v5.0 实测 |
|---|---|---|---|
| HUAWEI MatePad 11.5"S（`TGR-W10`） | HarmonyOS 7.0.0.111（SP18C00E111R2P2） | 26 | 覆盖安装成功；1.5.0 新版**右侧栏「信息」**正常打开（标题/用时/步骤/改动文件/tokens 每秒/上下文，工作区、模型、思考深度、权限、计划模式、Agent 预设、主机、版本都在）；`boot.json` 为 `strikes:1` + `killed`/原因未知但界面无恢复卡片；自定义桌宠正常；引擎 `engineRun` |
| HUAWEI Pura X View（`VOL-AL00`） | HarmonyOS 7.0.0.115（SP10C00E100R5P6） | 26 | 本版**未重装**（设备当时没连上）；上一版 v4.2 上桌宠、卡片、引擎正常 |

扫码 / 语音 / 分享的修复与 v4.2 用的是同一份 ArkTS（1.5.0 没改 `app/ohos/`），v4.2 已在平板上实测能拉起系统扫码页；v5.0 只换了 Dart 侧产物，未单独复测。

上表实测装的是这份**未签名包 + 本机调试证书**签出来的版本；签名只往包里加签名块，不改变包内代码。

## 分支

| 分支 | 内容 |
|---|---|
| `main` | v5.0：上游 `1.5.0`（`f1e8321`）+ 上面两处修改 |
| `wip/notify-pet` | 通知栏宠物实验（常驻工作状态通知带宠物图、完成通知），**未验证**：打包后启动崩溃，勿用于日常 |

## 构建与继续开发

```bash
git clone --depth 1 https://github.com/2676368593/dsh-go-ohos-v4
cd dsh-go-ohos-v4
```

- 鸿蒙工程构建见 [`app/ohos/README.md`](app/ohos/README.md)；Dart AOT 需要 macOS 工具链（与上游相同）。push 到 `main` 会跑 `.github/workflows/ohos-compile.yml` 编出 `app.so` + `flutter_assets`（artifact `ohos-aot-<sha>`）。
- 跟随上游：`git remote add upstream https://github.com/ccch1mneyyy/dsh-Go && git fetch upstream`。本仓库与上游历史独立，改动按补丁方式合并（v5.0 就是这么做的：整体换成上游 `f1e8321` 的树，再套这两处修改）。
- 上游仓库不收外部 PR，问题走 issue；这里的修复同样适合按上游 issue 格式反馈。