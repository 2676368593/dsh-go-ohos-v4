# DSH Go · 鸿蒙侧构建 v4.1

本仓库是上游 [dsh-Go](https://github.com/ccch1mneyyy/dsh-Go) 的**修改版**，面向 HarmonyOS（OHOS）侧的构建与缺陷修复。除下列改动外，源码与上游一致；应用正文说明见 [README.md](README.md)。

## 来源与许可

- 上游仓库：[dsh-Go](https://github.com/ccch1mneyyy/dsh-Go)。完整署名与致谢保留在上游仓库的 [README](https://github.com/ccch1mneyyy/dsh-Go/blob/main/README.md)。
- 许可证：**AGPL-3.0**（见 [LICENSE](LICENSE)、[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)）。本仓库的修改同样以 AGPL-3.0 发布。

## 版本对应

| 项 | 值 |
|---|---|
| 上游基线 | 上游 `85fb94a`（2026-11-29） |
| 应用包名 | `com.ztiehan.dshapp` |
| 可安装包 | [`dsh-go-v4-signed.hap`](https://github.com/2676368593/dsh-go-ohos-v4/releases/tag/v4)（122,399,636 字节，基于上游 `2068c27`） |
| v4.1 | 仅源码：把下面两处修复 rebase 到上游 `85fb94a`，没有出新包 |
| 签名 | 调试证书，只有登记过 UDID 的设备能装；其他设备请自行编译签名 |

## 改了什么

### 1. 桌宠冷启动总是回到内置宠物 · `app/lib/pets/pet_prefs.dart`

- **现象**：冷启动后桌宠永远是内置 Deepy，之前选的自定义宠物、自定义尺寸、缩放位置都不生效。
- **原因**：偏好里的 `pet.custom_height`、`pet.position` 可能是整数；`SharedPreferences.getDouble()` 内部 `as double?` 强转直接抛异常，整次 `PetPrefsController._load()` 落进 catch，只保留默认值。
- **改动**：新增 `_number()`，按 `num` 读数再 `toDouble()`，读不到才用默认值。选中的宠物、尺寸、缩放与位置在冷启动后保持不变。

### 2. 关掉自启动后空闲界面被「引擎没有正常退出」卡片盖住 · `app/lib/ui/safe_mode/engine_failure_card.dart`

- **现象**：App 被系统回收或强杀过一次后，再打开时恢复卡片常驻，盖住空闲界面。
- **原因**：`boot.json` 留下 `kind=killed` + `causeUnknown` 的失败记录；自启动关闭时没有流程会清掉它，而旧规则是「有 failure 且引擎空闲」就出卡片。
- **改动**：这类一次性的不干净退出要连续两次（`strikes >= 2`）才出卡片，阈值与 `EngineControl.shouldAutoStart` 一致；`launchFailed`、`crashedEarly` 等真实启动失败仍立即出卡片。

合计 2 个文件、21 增 6 删。这两处在上游 `2068c27` → `85fb94a` 之间没有变化，所以补丁在 v4.1 上原样成立。

## 本版 HAP 额外包含（上一版修复，源码在 `ohos-patches/`）

| 补丁 | 作用 |
|---|---|
| `ohos-patches/native/dsh-image-codec/` | 自建 Node-API 插件 `libdsh_image_codec.so`：发图/看图用系统 `OH_ImageSourceNative_*` 解码，按质量梯度编码 |
| `ohos-patches/attach-local-index-fixed.js` | `@deepseek-ai/dsh-attachment-local` 的目录同步容错补丁，替换运行目录里同名 `lib/index.js` |

上游发布包的 `libs/arm64-v8a/` 缺 `libdsh_image_codec.so`、`libdsh_python.so`、`libdsh_workspace_grants.so` 三个原生库；本版 HAP 补了图片编解码这一个。

## 测试机型

| 机型 | 系统 | API |
|---|---|---|
| HUAWEI MatePad 11.5"S（`TGR-W20`） | HarmonyOS 7.0.0.111（SP18C00E111R2P2） | 26 |
| HUAWEI Pura X View（`VOL-AL00`） | HarmonyOS 7.0.0.115（SP10C00E100R5P6） | 26 |

在这两台机器上验证的是 `v4` 的安装包：冷启动直达自定义宠物、关自启动 + 强杀后无恢复卡片、发图正常。v4.1 只做源码 rebase，没有重新打包，所以这两项没有新的真机结果。

## 分支

| 分支 | 内容 |
|---|---|
| `main` | v4.1：上面两项修复 + 上游 `85fb94a` |
| `wip/notify-pet` | 通知栏宠物实验（常驻工作状态通知带宠物图、完成通知），**未验证**：打包后启动崩溃，勿用于日常 |

## 构建与继续开发

```bash
git clone --depth 1 https://github.com/2676368593/dsh-go-ohos-v4
cd dsh-go-ohos-v4
```

- 鸿蒙工程构建见 [`app/ohos/README.md`](app/ohos/README.md)；Dart AOT 需要 macOS 工具链（与上游相同）。仓库自带 `.github/workflows/ohos-compile.yml`，push 到 `main` 会在这条流水线上编出 `libapp.so`。
- 跟随上游：`git remote add upstream https://github.com/ccch1mneyyy/dsh-Go && git fetch upstream`。本仓库与上游历史独立，改动按补丁方式合并（v4.1 就是这么做的：整体换成上游 `85fb94a` 的树，再套这两处补丁）。
- 上游仓库不收外部 PR，问题走 issue；这里的修复同样适合按上游 issue 格式反馈。