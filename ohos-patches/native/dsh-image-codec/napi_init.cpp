// libdsh_image_codec.so — OpenHarmony image codec binding for DSH Go.
//
// Loaded by runtime/ohos/image/preload.mjs through
//   require('@dsh-go/ohos-native').load('image-codec').binding
// (process.dlopen of <app native lib dir>/libdsh_image_codec.so).
//
// The OpenHarmony image NDK entry points live in different system libraries on
// different builds (libimage_source.so vs libimage_source_ndk.z.so), so every
// symbol is resolved with dlopen+dlsym instead of a link-time import. That keeps
// the addon loadable and makes the actual layout visible in the log.

#include <node_api.h>
#include "napi_dsh_rename.h"

#include <dlfcn.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <hilog/log.h>
#include <multimedia/image_framework/image/image_common.h>
#include <multimedia/image_framework/image/image_source_native.h>
#include <multimedia/image_framework/image/image_packer_native.h>
#include <multimedia/image_framework/image/pixelmap_native.h>

#ifndef PIXEL_FORMAT_RGBA_8888_VAL
#define PIXEL_FORMAT_RGBA_8888_VAL 3
#endif

namespace {

constexpr uint32_t kCapBytes = 50u * 1024u * 1024u;
const char* const kBuildPrefix =
    "oh-image-ndk26-v1;decode=rgba8-sdr-srgb;resize=high-fit-inside;"
    "orient=explicit;quality=85,75,60;cap=52428800;verify=container+decode;getcolor=";
const char* const kPolicy = "destroy";
const char* const kLogTag = "DshImgCodec";

// ---------------------------------------------------------------------------
// Resolved system API
// ---------------------------------------------------------------------------

struct Api {
  Image_ErrorCode (*Source_CreateFromData)(uint8_t*, size_t, OH_ImageSourceNative**);
  Image_ErrorCode (*Source_CreatePixelmap)(OH_ImageSourceNative*, OH_DecodingOptions*,
                                           OH_PixelmapNative**);
  Image_ErrorCode (*Source_Release)(OH_ImageSourceNative*);

  Image_ErrorCode (*Options_Create)(OH_DecodingOptions**);
  Image_ErrorCode (*Options_Release)(OH_DecodingOptions*);
  Image_ErrorCode (*Options_SetDesiredSize)(OH_DecodingOptions*, Image_Size*);
  Image_ErrorCode (*Options_SetPixelFormat)(OH_DecodingOptions*, int32_t);
  Image_ErrorCode (*Options_SetIndex)(OH_DecodingOptions*, uint32_t);

  Image_ErrorCode (*PixelInfo_Create)(OH_Pixelmap_ImageInfo**);
  Image_ErrorCode (*PixelInfo_Release)(OH_Pixelmap_ImageInfo*);
  Image_ErrorCode (*PixelInfo_GetWidth)(OH_Pixelmap_ImageInfo*, uint32_t*);
  Image_ErrorCode (*PixelInfo_GetHeight)(OH_Pixelmap_ImageInfo*, uint32_t*);
  Image_ErrorCode (*Pixelmap_GetInfo)(OH_PixelmapNative*, OH_Pixelmap_ImageInfo*);
  Image_ErrorCode (*Pixelmap_Release)(OH_PixelmapNative*);

  Image_ErrorCode (*Packer_Create)(OH_ImagePackerNative**);
  Image_ErrorCode (*Packer_Release)(OH_ImagePackerNative*);
  Image_ErrorCode (*Packer_PackPixelmap)(OH_ImagePackerNative*, OH_PackingOptions*,
                                         OH_PixelmapNative*, uint8_t*, size_t*);
  Image_ErrorCode (*Pack_Create)(OH_PackingOptions**);
  Image_ErrorCode (*Pack_Release)(OH_PackingOptions*);
  Image_ErrorCode (*Pack_SetMimeType)(OH_PackingOptions*, Image_MimeType*);
  Image_ErrorCode (*Pack_SetQuality)(OH_PackingOptions*, uint32_t);
};

Api g_api;
bool g_ready = false;
char g_diag[512] = {0};

struct LibSet {
  const char* name;
  void* handle;
  int resolved;
};

LibSet g_libs[] = {
    {"libimage_source.so", nullptr, 0},
    {"libimage_source_ndk.z.so", nullptr, 0},
    {"libimage_source.z.so", nullptr, 0},
    {"libimage_packer.so", nullptr, 0},
    {"libimage_packer_ndk.z.so", nullptr, 0},
    {"libimage_packer.z.so", nullptr, 0},
    {"libpixelmap.so", nullptr, 0},
    {"libpixelmap_ndk.z.so", nullptr, 0},
    {"libpixelmap.z.so", nullptr, 0},
    {"libimage_common.so", nullptr, 0},
};
constexpr int kLibCount = static_cast<int>(sizeof(g_libs) / sizeof(g_libs[0]));

void* FindSymbol(const char* name) {
  for (int i = 0; i < kLibCount; ++i) {
    if (g_libs[i].handle == nullptr) {
      g_libs[i].handle = dlopen(g_libs[i].name, RTLD_LAZY | RTLD_LOCAL);
    }
    if (g_libs[i].handle == nullptr) continue;
    void* symbol = dlsym(g_libs[i].handle, name);
    if (symbol != nullptr) {
      g_libs[i].resolved += 1;
      return symbol;
    }
  }
  return nullptr;
}

template <typename T>
bool Bind(T* slot, const char* name) {
  void* symbol = FindSymbol(name);
  if (symbol == nullptr) return false;
  *slot = reinterpret_cast<T>(symbol);
  return true;
}

bool ResolveApi() {
  int missing = 0;
  int total = 0;
  auto need = [&](bool ok) {
    ++total;
    if (!ok) ++missing;
  };
  need(Bind(&g_api.Source_CreateFromData, "OH_ImageSourceNative_CreateFromData"));
  need(Bind(&g_api.Source_CreatePixelmap, "OH_ImageSourceNative_CreatePixelmap"));
  need(Bind(&g_api.Source_Release, "OH_ImageSourceNative_Release"));
  need(Bind(&g_api.Options_Create, "OH_DecodingOptions_Create"));
  need(Bind(&g_api.Options_Release, "OH_DecodingOptions_Release"));
  need(Bind(&g_api.Options_SetDesiredSize, "OH_DecodingOptions_SetDesiredSize"));
  need(Bind(&g_api.Options_SetPixelFormat, "OH_DecodingOptions_SetPixelFormat"));
  need(Bind(&g_api.Options_SetIndex, "OH_DecodingOptions_SetIndex"));
  need(Bind(&g_api.PixelInfo_Create, "OH_PixelmapImageInfo_Create"));
  need(Bind(&g_api.PixelInfo_Release, "OH_PixelmapImageInfo_Release"));
  need(Bind(&g_api.PixelInfo_GetWidth, "OH_PixelmapImageInfo_GetWidth"));
  need(Bind(&g_api.PixelInfo_GetHeight, "OH_PixelmapImageInfo_GetHeight"));
  need(Bind(&g_api.Pixelmap_GetInfo, "OH_PixelmapNative_GetImageInfo"));
  need(Bind(&g_api.Pixelmap_Release, "OH_PixelmapNative_Release"));
  need(Bind(&g_api.Packer_Create, "OH_ImagePackerNative_Create"));
  need(Bind(&g_api.Packer_Release, "OH_ImagePackerNative_Release"));
  need(Bind(&g_api.Packer_PackPixelmap, "OH_ImagePackerNative_PackToDataFromPixelmap"));
  need(Bind(&g_api.Pack_Create, "OH_PackingOptions_Create"));
  need(Bind(&g_api.Pack_Release, "OH_PackingOptions_Release"));
  need(Bind(&g_api.Pack_SetMimeType, "OH_PackingOptions_SetMimeType"));
  need(Bind(&g_api.Pack_SetQuality, "OH_PackingOptions_SetQuality"));

  std::snprintf(g_diag, sizeof(g_diag), "resolved %d/%d (missing %d)", total - missing, total,
                missing);
  return missing == 0;
}

// ---------------------------------------------------------------------------
// Container facts
// ---------------------------------------------------------------------------

struct Facts {
  uint32_t width = 0;
  uint32_t height = 0;
  const char* mime = nullptr;
  bool hasAlpha = false;
  uint32_t frames = 1;
  uint32_t bitDepth = 8;
  int32_t orientation = 1;
};

void ReadBe16(const uint8_t* p, uint32_t* out) {
  *out = (static_cast<uint32_t>(p[0]) << 8) | static_cast<uint32_t>(p[1]);
}

void ReadBe32(const uint8_t* p, uint32_t* out) {
  *out = (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) |
         (static_cast<uint32_t>(p[2]) << 8) | static_cast<uint32_t>(p[3]);
}

void ReadLe16(const uint8_t* p, uint32_t* out) {
  *out = static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8);
}

bool ParseJpeg(const uint8_t* d, size_t n, Facts* f) {
  size_t pos = 2;
  while (pos + 4 <= n) {
    if (d[pos] != 0xFF) {
      ++pos;
      continue;
    }
    const uint8_t marker = d[pos + 1];
    if (marker == 0xFF) {
      ++pos;
      continue;
    }
    if (marker == 0xD8 || marker == 0xD9 || (marker >= 0xD0 && marker <= 0xD7)) {
      pos += 2;
      continue;
    }
    uint32_t segLen = 0;
    ReadBe16(d + pos + 2, &segLen);
    if (segLen < 2 || pos + 2 + segLen > n) return false;
    const bool sof = marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 &&
                     marker != 0xCC;
    if (sof) {
      if (segLen < 7) return false;
      uint32_t h = 0, w = 0;
      ReadBe16(d + pos + 5, &h);
      ReadBe16(d + pos + 7, &w);
      if (w == 0 || h == 0) return false;
      f->width = w;
      f->height = h;
      f->mime = "image/jpeg";
      f->hasAlpha = false;
      return true;
    }
    pos += 2 + segLen;
  }
  return false;
}

bool ParsePng(const uint8_t* d, size_t n, Facts* f) {
  if (n < 33) return false;
  uint32_t w = 0, h = 0;
  ReadBe32(d + 16, &w);
  ReadBe32(d + 20, &h);
  if (w == 0 || h == 0) return false;
  const uint8_t depth = d[24];
  const uint8_t color = d[25];
  f->width = w;
  f->height = h;
  f->mime = "image/png";
  f->hasAlpha = (color == 4 || color == 6);
  f->bitDepth = depth == 16 ? 16 : 8;
  return true;
}

bool ParseGif(const uint8_t* d, size_t n, Facts* f) {
  if (n < 13) return false;
  uint32_t w = 0, h = 0;
  ReadLe16(d + 6, &w);
  ReadLe16(d + 8, &h);
  if (w == 0 || h == 0) return false;
  f->width = w;
  f->height = h;
  f->mime = "image/gif";
  f->hasAlpha = true;
  return true;
}

bool ParseWebp(const uint8_t* d, size_t n, Facts* f) {
  if (n < 30) return false;
  const uint8_t* chunk = d + 12;
  if (std::memcmp(chunk, "VP8X", 4) == 0) {
    const uint8_t flags = d[20];
    f->width = (static_cast<uint32_t>(d[24]) | (static_cast<uint32_t>(d[25]) << 8) |
                (static_cast<uint32_t>(d[26]) << 16)) + 1;
    f->height = (static_cast<uint32_t>(d[27]) | (static_cast<uint32_t>(d[28]) << 8) |
                 (static_cast<uint32_t>(d[29]) << 16)) + 1;
    f->mime = "image/webp";
    f->hasAlpha = (flags & 0x10) != 0;
    return f->width > 0 && f->height > 0;
  }
  if (std::memcmp(chunk, "VP8 ", 4) == 0) {
    uint32_t w = 0, h = 0;
    ReadLe16(d + 26, &w);
    ReadLe16(d + 28, &h);
    f->width = w & 0x3FFFu;
    f->height = h & 0x3FFFu;
    f->mime = "image/webp";
    f->hasAlpha = false;
    return f->width > 0 && f->height > 0;
  }
  if (std::memcmp(chunk, "VP8L", 4) == 0) {
    if (n < 25) return false;
    const uint32_t bits = static_cast<uint32_t>(d[21]) | (static_cast<uint32_t>(d[22]) << 8) |
                          (static_cast<uint32_t>(d[23]) << 16) |
                          (static_cast<uint32_t>(d[24]) << 24);
    f->width = (bits & 0x3FFFu) + 1;
    f->height = ((bits >> 14) & 0x3FFFu) + 1;
    f->mime = "image/webp";
    f->hasAlpha = true;
    return true;
  }
  return false;
}

bool ParseContainer(const uint8_t* d, size_t n, Facts* f) {
  if (d == nullptr || n < 12) return false;
  if (d[0] == 0xFF && d[1] == 0xD8) return ParseJpeg(d, n, f);
  if (d[0] == 0x89 && d[1] == 0x50 && d[2] == 0x4E && d[3] == 0x47) return ParsePng(d, n, f);
  if (d[0] == 'G' && d[1] == 'I' && d[2] == 'F' && d[3] == '8') return ParseGif(d, n, f);
  if (d[0] == 'R' && d[1] == 'I' && d[2] == 'F' && d[3] == 'F' && d[8] == 'W' && d[9] == 'E' &&
      d[10] == 'B' && d[11] == 'P') {
    return ParseWebp(d, n, f);
  }
  return false;
}

// ---------------------------------------------------------------------------
// NAPI helpers
// ---------------------------------------------------------------------------

napi_value MakeFacts(napi_env env, const Facts& f) {
  napi_value o = nullptr;
  if (napi_create_object(env, &o) != napi_ok) return nullptr;
  napi_value v = nullptr;
  napi_create_uint32(env, f.width, &v);
  napi_set_named_property(env, o, "width", v);
  napi_create_uint32(env, f.height, &v);
  napi_set_named_property(env, o, "height", v);
  napi_create_string_utf8(env, f.mime ? f.mime : "image/jpeg", NAPI_AUTO_LENGTH, &v);
  napi_set_named_property(env, o, "mimeType", v);
  napi_create_int32(env, f.orientation, &v);
  napi_set_named_property(env, o, "orientation", v);
  napi_create_uint32(env, f.frames, &v);
  napi_set_named_property(env, o, "frameCount", v);
  napi_create_uint32(env, f.bitDepth, &v);
  napi_set_named_property(env, o, "bitDepth", v);
  napi_create_string_utf8(env, "srgb", NAPI_AUTO_LENGTH, &v);
  napi_set_named_property(env, o, "colorSpace", v);
  napi_get_boolean(env, f.hasAlpha, &v);
  napi_set_named_property(env, o, "hasAlpha", v);
  napi_get_boolean(env, false, &v);
  napi_set_named_property(env, o, "retainedMetadata", v);
  return o;
}

bool GetBytes(napi_env env, napi_value value, uint8_t** data, size_t* len) {
  bool isBuffer = false;
  if (napi_is_buffer(env, value, &isBuffer) != napi_ok || !isBuffer) return false;
  void* raw = nullptr;
  if (napi_get_buffer_info(env, value, &raw, len) != napi_ok) return false;
  *data = static_cast<uint8_t*>(raw);
  return *data != nullptr && *len > 0;
}

napi_value Throw(napi_env env, const char* code, const char* message) {
  napi_throw_error(env, code, message);
  return nullptr;
}

// ---------------------------------------------------------------------------
// Frame
// ---------------------------------------------------------------------------

struct Frame {
  uint8_t* bytes = nullptr;
  size_t len = 0;
  Facts facts;
  OH_ImageSourceNative* source = nullptr;
  OH_PixelmapNative* pixelmap = nullptr;
};

void ReleaseFrame(Frame* frame) {
  if (frame == nullptr) return;
  if (frame->pixelmap != nullptr && g_api.Pixelmap_Release) {
    g_api.Pixelmap_Release(frame->pixelmap);
    frame->pixelmap = nullptr;
  }
  if (frame->source != nullptr && g_api.Source_Release) {
    g_api.Source_Release(frame->source);
    frame->source = nullptr;
  }
  if (frame->bytes != nullptr) {
    std::free(frame->bytes);
    frame->bytes = nullptr;
  }
  delete frame;
}

bool ReadPixelmapSize(OH_PixelmapNative* pm, uint32_t* w, uint32_t* h) {
  OH_Pixelmap_ImageInfo* info = nullptr;
  if (!g_ready || !g_api.PixelInfo_Create) return false;
  if (g_api.PixelInfo_Create(&info) != IMAGE_SUCCESS) return false;
  bool ok = false;
  if (g_api.Pixelmap_GetInfo(pm, info) == IMAGE_SUCCESS) {
    uint32_t vw = 0, vh = 0;
    if (g_api.PixelInfo_GetWidth(info, &vw) == IMAGE_SUCCESS &&
        g_api.PixelInfo_GetHeight(info, &vh) == IMAGE_SUCCESS && vw > 0 && vh > 0) {
      *w = vw;
      *h = vh;
      ok = true;
    }
  }
  g_api.PixelInfo_Release(info);
  return ok;
}

bool DecodeAt(Frame* frame, uint32_t wantW, uint32_t wantH) {
  if (frame->pixelmap != nullptr) {
    g_api.Pixelmap_Release(frame->pixelmap);
    frame->pixelmap = nullptr;
  }
  OH_DecodingOptions* options = nullptr;
  if (g_api.Options_Create(&options) != IMAGE_SUCCESS) return false;
  Image_Size size;
  size.width = wantW;
  size.height = wantH;
  bool ok = false;
  if (g_api.Options_SetDesiredSize(options, &size) == IMAGE_SUCCESS &&
      g_api.Options_SetPixelFormat(options, PIXEL_FORMAT_RGBA_8888_VAL) == IMAGE_SUCCESS &&
      g_api.Options_SetIndex(options, 0) == IMAGE_SUCCESS) {
    OH_PixelmapNative* pm = nullptr;
    if (g_api.Source_CreatePixelmap(frame->source, options, &pm) == IMAGE_SUCCESS &&
        pm != nullptr) {
      frame->pixelmap = pm;
      ok = true;
    }
  }
  g_api.Options_Release(options);
  return ok;
}

uint8_t* PackPixelmap(Frame* frame, const char* mime, uint32_t quality, size_t* outLen) {
  OH_ImagePackerNative* packer = nullptr;
  if (g_api.Packer_Create(&packer) != IMAGE_SUCCESS) return nullptr;
  OH_PackingOptions* options = nullptr;
  uint8_t* out = nullptr;
  if (g_api.Pack_Create(&options) == IMAGE_SUCCESS) {
    Image_MimeType format;
    format.data = const_cast<char*>(mime);
    format.size = std::strlen(mime);
    if (g_api.Pack_SetMimeType(options, &format) == IMAGE_SUCCESS &&
        g_api.Pack_SetQuality(options, quality) == IMAGE_SUCCESS) {
      size_t capacity = 1u << 20;
      while (capacity <= 96u * 1024u * 1024u) {
        uint8_t* buffer = static_cast<uint8_t*>(std::malloc(capacity));
        if (buffer == nullptr) break;
        size_t written = capacity;
        const Image_ErrorCode rc =
            g_api.Packer_PackPixelmap(packer, options, frame->pixelmap, buffer, &written);
        if (rc == IMAGE_SUCCESS && written > 0 && written <= capacity) {
          out = buffer;
          *outLen = written;
          break;
        }
        std::free(buffer);
        capacity *= 2;
      }
    }
    g_api.Pack_Release(options);
  }
  g_api.Packer_Release(packer);
  return out;
}

// ---------------------------------------------------------------------------
// JS-visible functions
// ---------------------------------------------------------------------------

napi_value Inspect(napi_env env, napi_callback_info info) {
  size_t argc = 1;
  napi_value argv[1] = {nullptr};
  if (napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr) != napi_ok || argc < 1) {
    return Throw(env, "INVALID_IMAGE", "Expected encoded image bytes.");
  }
  uint8_t* data = nullptr;
  size_t len = 0;
  if (!GetBytes(env, argv[0], &data, &len)) {
    return Throw(env, "INVALID_IMAGE", "Expected non-shared encoded image bytes.");
  }
  Facts facts;
  if (!ParseContainer(data, len, &facts)) {
    return Throw(env, "INVALID_IMAGE", "Unsupported or malformed image data.");
  }
  return MakeFacts(env, facts);
}

napi_value FrameEncode(napi_env env, napi_callback_info info) {
  size_t argc = 1;
  napi_value argv[1] = {nullptr};
  void* data = nullptr;
  if (napi_get_cb_info(env, info, &argc, argv, nullptr, &data) != napi_ok) {
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Image encoding target is invalid.");
  }
  Frame* frame = static_cast<Frame*>(data);
  if (frame == nullptr || frame->source == nullptr) {
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Image frame is not open.");
  }
  if (!g_ready) {
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "The packaged image codec is unavailable.");
  }
  if (argc < 1 || argv[0] == nullptr) {
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Image encoding target is invalid.");
  }

  uint32_t wantW = 0, wantH = 0;
  double softMax = 0;
  char format[16] = {0};
  napi_value prop = nullptr;
  if (napi_get_named_property(env, argv[0], "width", &prop) == napi_ok) {
    napi_get_value_uint32(env, prop, &wantW);
  }
  if (napi_get_named_property(env, argv[0], "height", &prop) == napi_ok) {
    napi_get_value_uint32(env, prop, &wantH);
  }
  if (napi_get_named_property(env, argv[0], "maxBytes", &prop) == napi_ok) {
    napi_get_value_double(env, prop, &softMax);
  }
  if (napi_get_named_property(env, argv[0], "format", &prop) == napi_ok) {
    size_t copied = 0;
    napi_get_value_string_utf8(env, prop, format, sizeof(format), &copied);
  }
  if (wantW == 0 || wantH == 0) {
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Image encoding target is invalid.");
  }
  if (wantW > frame->facts.width) wantW = frame->facts.width;
  if (wantH > frame->facts.height) wantH = frame->facts.height;
  if (wantW == 0 || wantH == 0) {
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Image encoding target is invalid.");
  }

  const bool webp = frame->facts.hasAlpha || std::strcmp(format, "webp") == 0;
  const char* mime = webp ? "image/webp" : "image/jpeg";

  if (!DecodeAt(frame, wantW, wantH)) {
    OH_LOG_Print(LOG_APP, LOG_ERROR, 0xFF00, kLogTag, "decode failed (%{public}ux%{public}u)", wantW,
                 wantH);
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Unable to decode the image for normalization.");
  }
  uint32_t outW = 0, outH = 0;
  if (!ReadPixelmapSize(frame->pixelmap, &outW, &outH) || outW == 0 || outH == 0) {
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Decoded image facts are unavailable.");
  }
  if (outW > wantW || outH > wantH) {
    const uint32_t clampW = outW > wantW ? wantW : outW;
    const uint32_t clampH = outH > wantH ? wantH : outH;
    if (!DecodeAt(frame, clampW, clampH) || !ReadPixelmapSize(frame->pixelmap, &outW, &outH) ||
        outW > wantW || outH > wantH) {
      return Throw(env, "ATTACHMENT_WRITE_FAILED",
                   "Native encoding did not return verified image facts.");
    }
  }

  const uint32_t ladder[3] = {85, 75, 60};
  const size_t targetBytes = softMax > 0 ? static_cast<size_t>(softMax) : kCapBytes;
  uint8_t* best = nullptr;
  size_t bestLen = 0;
  uint32_t bestQuality = 0;
  for (uint32_t i = 0; i < 3; ++i) {
    size_t packed = 0;
    uint8_t* buffer = PackPixelmap(frame, mime, ladder[i], &packed);
    if (buffer == nullptr) {
      if (best != nullptr) break;
      OH_LOG_Print(LOG_APP, LOG_ERROR, 0xFF00, kLogTag, "pack failed q=%{public}u",
                   ladder[i]);
      return Throw(env, "ATTACHMENT_WRITE_FAILED", "Native image encoding failed.");
    }
    if (best == nullptr || packed < bestLen) {
      if (best != nullptr) std::free(best);
      best = buffer;
      bestLen = packed;
      bestQuality = ladder[i];
    } else {
      std::free(buffer);
    }
    if (bestLen <= targetBytes) break;
  }
  if (best == nullptr || bestLen == 0) {
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Native image encoding failed.");
  }

  napi_value result = nullptr;
  if (napi_create_object(env, &result) != napi_ok) {
    std::free(best);
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Unable to build the encoding result.");
  }
  napi_value bufferValue = nullptr;
  if (napi_create_buffer_copy(env, bestLen, best, nullptr, &bufferValue) != napi_ok) {
    std::free(best);
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Unable to copy encoded image bytes.");
  }
  std::free(best);
  napi_set_named_property(env, result, "data", bufferValue);

  napi_value v = nullptr;
  napi_create_uint32(env, bestQuality, &v);
  napi_set_named_property(env, result, "quality", v);
  napi_create_string_utf8(env, mime, NAPI_AUTO_LENGTH, &v);
  napi_set_named_property(env, result, "mimeType", v);

  Facts encoded;
  encoded.width = outW;
  encoded.height = outH;
  encoded.mime = mime;
  encoded.hasAlpha = webp;
  napi_set_named_property(env, result, "encodedFacts", MakeFacts(env, encoded));
  return result;
}

napi_value FrameClose(napi_env env, napi_callback_info info) {
  void* data = nullptr;
  napi_get_cb_info(env, info, nullptr, nullptr, nullptr, &data);
  ReleaseFrame(static_cast<Frame*>(data));
  napi_value undef = nullptr;
  napi_get_undefined(env, &undef);
  return undef;
}

napi_value Open(napi_env env, napi_callback_info info) {
  size_t argc = 2;
  napi_value argv[2] = {nullptr, nullptr};
  if (napi_get_cb_info(env, info, &argc, argv, nullptr, nullptr) != napi_ok || argc < 1) {
    return Throw(env, "INVALID_IMAGE", "Expected encoded image bytes.");
  }
  if (!g_ready) {
    return Throw(env, "OHOS_IMAGE_CODEC_UNAVAILABLE", "The packaged image codec is unavailable.");
  }
  uint8_t* data = nullptr;
  size_t len = 0;
  if (!GetBytes(env, argv[0], &data, &len)) {
    return Throw(env, "INVALID_IMAGE", "Expected non-shared encoded image bytes.");
  }
  Facts facts;
  if (!ParseContainer(data, len, &facts)) {
    return Throw(env, "INVALID_IMAGE", "Unsupported or malformed image data.");
  }

  Frame* frame = new Frame();
  frame->facts = facts;
  frame->len = len;
  frame->bytes = static_cast<uint8_t*>(std::malloc(len));
  if (frame->bytes == nullptr) {
    ReleaseFrame(frame);
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Out of memory.");
  }
  std::memcpy(frame->bytes, data, len);

  OH_ImageSourceNative* source = nullptr;
  if (g_api.Source_CreateFromData(frame->bytes, frame->len, &source) != IMAGE_SUCCESS ||
      source == nullptr) {
    OH_LOG_Print(LOG_APP, LOG_ERROR, 0xFF00, kLogTag, "CreateFromData failed (len=%{public}zu)",
                 len);
    ReleaseFrame(frame);
    return Throw(env, "INVALID_IMAGE", "Unsupported or malformed image data.");
  }
  frame->source = source;

  if (!DecodeAt(frame, facts.width, facts.height)) {
    OH_LOG_Print(LOG_APP, LOG_ERROR, 0xFF00, kLogTag, "initial decode failed");
    ReleaseFrame(frame);
    return Throw(env, "INVALID_IMAGE", "Unsupported or malformed image data.");
  }

  napi_value result = nullptr;
  if (napi_create_object(env, &result) != napi_ok) {
    ReleaseFrame(frame);
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Unable to build the image frame.");
  }
  napi_set_named_property(env, result, "sourceFacts", MakeFacts(env, frame->facts));

  napi_value encodeFn = nullptr;
  if (napi_create_function(env, "encode", NAPI_AUTO_LENGTH, FrameEncode, frame, &encodeFn) !=
      napi_ok) {
    ReleaseFrame(frame);
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Unable to build the image frame.");
  }
  napi_set_named_property(env, result, "encode", encodeFn);

  napi_value closeFn = nullptr;
  if (napi_create_function(env, "close", NAPI_AUTO_LENGTH, FrameClose, frame, &closeFn) != napi_ok) {
    ReleaseFrame(frame);
    return Throw(env, "ATTACHMENT_WRITE_FAILED", "Unable to build the image frame.");
  }
  napi_set_named_property(env, result, "close", closeFn);
  return result;
}

napi_value Init(napi_env env, napi_value exports) {
  g_ready = ResolveApi();
  char identity[256];
  std::snprintf(identity, sizeof(identity), "%s%s", kBuildPrefix, kPolicy);
  OH_LOG_Print(LOG_APP, LOG_INFO, 0xFF00, kLogTag, "init: %{public}s ready=%{public}d",
               g_diag, g_ready ? 1 : 0);
  if (!g_ready) return nullptr;  // leave the addon unregistered; preload records the failure

  napi_value v = nullptr;
  napi_get_boolean(env, true, &v);
  napi_set_named_property(env, exports, "available", v);
  napi_get_boolean(env, false, &v);
  napi_set_named_property(env, exports, "fixtureOnly", v);
  napi_create_string_utf8(env, kPolicy, NAPI_AUTO_LENGTH, &v);
  napi_set_named_property(env, exports, "colorGetterPolicy", v);
  napi_create_string_utf8(env, identity, NAPI_AUTO_LENGTH, &v);
  napi_set_named_property(env, exports, "codecIdentity", v);

  napi_value fn = nullptr;
  napi_create_function(env, "inspect", NAPI_AUTO_LENGTH, Inspect, nullptr, &fn);
  napi_set_named_property(env, exports, "inspect", fn);
  napi_create_function(env, "open", NAPI_AUTO_LENGTH, Open, nullptr, &fn);
  napi_set_named_property(env, exports, "open", fn);
  return exports;
}

}  // namespace

extern "C" {

__attribute__((visibility("default"))) napi_value napi_register_module_v1(napi_env env,
                                                                        napi_value exports) {
  return Init(env, exports);
}

__attribute__((visibility("default"))) uint32_t node_api_module_get_api_version_v1(void) {
  return 8;
}

}  // extern "C"