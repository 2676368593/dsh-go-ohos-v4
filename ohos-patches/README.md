# ohos-patches

本版 HAP 相对上游发布包的补丁。V4 的两项 Dart 修复不在这个目录，已直接改在 `app/lib/`。

## native/dsh-image-codec

补上发布包缺失的 `libdsh_image_codec.so`（Node-API 插件，产物 1.38 MB）。

- 调用方：`runtime/ohos/image/preload.mjs` → `require('@dsh-go/ohos-native').load('image-codec')` → `dlopen <应用 lib 目录>/libdsh_image_codec.so`。
- 解码：`OH_ImageSourceNative_CreateFromData` → `OH_DecodingOptions_SetDesiredSize` 缩放到目标尺寸。
- 编码：`OH_ImagePackerNative_PackToDataFromPixelmap`，有 alpha 出 WebP，否则 JPEG，质量 85/75/60 梯度。
- 设备上这些符号在 `libimage_source.so` / `libimage_packer.so` / `libpixelmap.so` 里，插件在运行期 `dlopen` + `dlsym` 解析（21 个符号全部命中），不直接链接 `libimage_source_ndk.z.so`。
- 编译参数：`-O2 -fPIC -shared -std=c++17 -fno-exceptions -fno-rtti -static-libstdc++ -fvisibility=hidden -Wl,--exclude-libs,ALL -Wl,-soname,libdsh_image_codec.so`，链接 `-l:libnode.so -l:libhilog_ndk.z.so`；`libnode.so` 从 HAP 的 `libs/arm64-v8a/` 取，未入库。
- 加载成功时 hilog 打印 `DshImgCodec: init: resolved 21/21 (missing 0) ready=1`。
- 文件：`napi_init.cpp`、`napi_dsh_rename.h`（由 `libnode.so` 导出表生成，`napi_*` → `dsh_napi_*`）。

## attach-local-index-fixed.js

替换运行目录里的 `@deepseek-ai/dsh-attachment-local/lib/index.js`：目录同步失败不再让整次发送报错。