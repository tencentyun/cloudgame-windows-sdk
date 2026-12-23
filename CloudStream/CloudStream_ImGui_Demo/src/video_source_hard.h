#pragma once

// video_source_hard.h - 硬解视频帧（GPU 纹理）进入录制的实现
// 客户用硬解时再额外拷这一个文件。
// 硬解帧没有 CPU 像素数据，必须按平台把纹理读回成 I420 再交给 ScreenRecorder：
//   macOS  ：CVPixelBuffer（通常 NV12 双平面）→ 锁定后按行拷贝并转成 I420；不限制 IOSurface。
//   Windows：ID3D11Texture2D（RGBA8 或 NV12）→ Staging 纹理回读（见 SDK D3D11TextureBuffer::ToI420，
//            客户需要拿自己的 ID3D11Device 调用；本 Demo 未在 Windows 上验证）。
//   Linux  ：SDK 暂无硬解，始终走软解。
#include "screen_recorder.h"

class HardVideoSource {
 public:
  // 在 TcrSdk 视频帧回调（硬解 / GPU 纹理）里调用。
  // 返回 false：平台不支持、像素格式不支持或队列已满。调用方应按帧类型回退到其他处理或不录这一帧。
  static bool Push(ScreenRecorder& recorder, const TcrGpuBuffer& gpu, int64_t timestamp_us);
};
