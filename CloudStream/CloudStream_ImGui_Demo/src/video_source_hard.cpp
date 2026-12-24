// video_source_hard.cpp - 硬解视频帧（GPU 纹理）进入录制
//
// 硬解帧没有 CPU 像素数据，必须按平台把纹理读回成 I420 再交给 ScreenRecorder。
// 本文件只负责"读回 + 转 I420"，编码/封装与软解共用 ScreenRecorder。
//
// macOS（已在本机验证）：TcrSdk 硬解帧是 CVPixelBuffer，像素格式为 NV12 双平面
//   （TCR_GPU_PIXEL_FORMAT_NV12，见 TcrGpuBuffer 注释）。回调期间 CVPixelBuffer 由
//   frame handle 持有，这里加锁读取并立刻转成 I420 拷贝出来。
// Windows（未在本机验证，给出同等实现要点）：TcrSdk 硬解帧是 ID3D11Texture2D（RGBA8），
//   需要创建 D3D11_USAGE_STAGING 纹理 CopyResource 后 Map 回读，再用 libyuv 转 I420；
//   可参考 SDK 内部 core/media/hw/d3d11_texture_buffer.cc 的 ToI420 实现。
// Linux：SDK 暂无硬解。

#include "video_source_hard.h"

#include <cstring>

#if defined(__APPLE__)
#  include <CoreVideo/CoreVideo.h>
#endif

namespace {

#if defined(__APPLE__)
bool CvPixelBufferToI420(CVPixelBufferRef pb, TcrI420Buffer* out, std::vector<uint8_t>* y, std::vector<uint8_t>* u,
                         std::vector<uint8_t>* v) {
  if (!pb) return false;
  const OSType fmt = CVPixelBufferGetPixelFormatType(pb);
  if (fmt != kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange && fmt != kCVPixelFormatType_420YpCbCr8BiPlanarFullRange) {
    return false;  // 非 NV12（例如 RGBA）不支持，客户可按需扩展
  }
  if (CVPixelBufferLockBaseAddress(pb, kCVPixelBufferLock_ReadOnly) != kCVReturnSuccess) return false;
  const int w = (int)CVPixelBufferGetWidth(pb);
  const int h = (int)CVPixelBufferGetHeight(pb);
  const uint8_t* src_y = static_cast<const uint8_t*>(CVPixelBufferGetBaseAddressOfPlane(pb, 0));
  const uint8_t* src_uv = static_cast<const uint8_t*>(CVPixelBufferGetBaseAddressOfPlane(pb, 1));
  const int src_stride_y = (int)CVPixelBufferGetBytesPerRowOfPlane(pb, 0);
  const int src_stride_uv = (int)CVPixelBufferGetBytesPerRowOfPlane(pb, 1);
  const int cw = (w + 1) / 2, ch = (h + 1) / 2;

  y->resize((size_t)w * h);
  u->resize((size_t)cw * ch);
  v->resize((size_t)cw * ch);
  // Y：整行拷贝
  for (int r = 0; r < h; ++r) std::memcpy(y->data() + (size_t)r * w, src_y + (size_t)r * src_stride_y, (size_t)w);
  // NV12 的 UV 交错 → I420 的 U、V 分开
  for (int r = 0; r < ch; ++r) {
    const uint8_t* row = src_uv + (size_t)r * src_stride_uv;
    uint8_t* du = u->data() + (size_t)r * cw;
    uint8_t* dv = v->data() + (size_t)r * cw;
    for (int c = 0; c < cw; ++c) {
      du[c] = row[2 * c];
      dv[c] = row[2 * c + 1];
    }
  }
  CVPixelBufferUnlockBaseAddress(pb, kCVPixelBufferLock_ReadOnly);

  out->data_y = y->data();
  out->data_u = u->data();
  out->data_v = v->data();
  out->stride_y = w;
  out->stride_u = cw;
  out->stride_v = cw;
  out->width = w;
  out->height = h;
  return true;
}
#endif

}  // namespace

bool HardVideoSource::Push(ScreenRecorder& recorder, const TcrGpuBuffer& gpu, int64_t timestamp_us) {
#if defined(__APPLE__)
  if (gpu.platform != TCR_GPU_PLATFORM_CVPIXELBUFFER || !gpu.handle) return false;
  std::vector<uint8_t> y, u, v;
  TcrI420Buffer i420 = {};
  if (!CvPixelBufferToI420(static_cast<CVPixelBufferRef>(gpu.handle), &i420, &y, &u, &v)) return false;
  return recorder.PushVideoI420(i420, timestamp_us, /*from_hard_source=*/true);
#elif defined(_WIN32)
  // Windows：D3D11 纹理 → Staging 回读 → libyuv 转 I420（客户按自己的 ID3D11Device 实现，本 Demo 未验证）
  (void)recorder;
  (void)gpu;
  (void)timestamp_us;
  return false;
#else
  (void)recorder;
  (void)gpu;
  (void)timestamp_us;
  return false;
#endif
}
