# 鸿蒙 7 上扫码 / 语音 / 分享 不可用 —— 修复记录（v4.2）

**结论**：不是设备缺能力，也不是权限问题。是 HAP 里 `ets/modules.abc` 中 HMS kit 的**模块请求写法**与 HarmonyOS 7 运行时的注册名不一致：老工具链落成 `@hms.core.scan.scanBarcode`（点号），运行时找不到模块，抛 `ReferenceError`，再被 `loadScanKit()` 的 `catch` 吞掉，界面只剩一句「二维码识别器不可用」。用 HarmonyOS 7 的 SDK 重编 ArkTS 后写法变成 `@hms:core.scan.scanBarcode`（冒号，和包内 `@ohos:file.fs` 是同一种形态），加载正常。

## 受影响范围

同一族的 `@hms.*` 静态导入共用一个写法，所以这次一起恢复：

| 能力 | 模块 |
|---|---|
| 扫码配对 | `@hms.core.scan.*`（Scan Kit） |
| 语音 | `@hms.ai.*`（语音识别相关） |
| 分享 / 协同 | `@hms.collaboration.*` |
| 办公文档 | `@hms.officeservice.*` |

`@kit.ScanKit` 只是编译期的聚合声明，改它没有用 —— 编出来的模块名一个字符都不会变。

## 修复方式

- **源码不动**：用 HarmonyOS 7 的 SDK（DevEco）重编 ArkTS，只替换 `ets/modules.abc`（以及 `ets/widgets.abc`）。
- **重打 HAP 时逐条沿用原条目的 `compress_type / external_attr / date_time`**：`resources/rawfile/dsh-runtime/runtime.zip` 与 `ets/*.abc` 必须是 **STORED**，否则安装器按偏移直读时报「解压时出错 / 安装未完成」。
- 包名仍是 `com.ztiehan.dshapp`，签名仍是同一套调试证书。

## 验证

| 版本 | 内容 | 结果 |
|---|---|---|
| v9 | 老 Dart + 新 ArkTS | 平板：点「扫码」不再红字，拉起系统扫码页，相机预览正常 |
| v4.2 | 新 Dart（`f378a18`）+ 新 ArkTS | 平板：同样拉起系统扫码页；手机 + 平板：桌宠、引擎、失败卡片逻辑都正常 |
| v5.0 | 上游 1.5.0 的 Dart + 同一份新 ArkTS | 平板：装得上、信息侧栏与桌宠正常；扫码未复测，修复与 v4.2 是同一份 abc |

## 给作者

正确修法是**用 HarmonyOS 6/7 时代的 DevEco 重编后发版**，源码不用改。此前那份《扫码问题报告》里建议的「改成 `@kit.ScanKit`」不成立。另外建议 `loadXxxKit()` 的 `catch` 把 `err.name/code/message` 打一条 hilog —— 这次就是靠这条日志一眼定位的。