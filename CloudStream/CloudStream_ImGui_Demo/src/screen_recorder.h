#pragma once

// screen_recorder.h - 把 TcrSdk 回调里的远端音视频帧写进一个 MP4 文件（方案 A 的参考实现）
//
// 文件分工（软解 / 硬解分开，客户可以按自己的解码方式只拷对应的文件）：
//   screen_recorder.{h,cpp}    公共：入队、时间戳推算、H.264/AAC 编码、MP4 封装、统计
//   video_source_soft.{h,cpp}  软解：TcrI420Buffer（I420）→ 入队
//   video_source_hard.{h,cpp}  硬解：TcrGpuBuffer（macOS CVPixelBuffer / Windows D3D11 纹理）→ 读回 I420 → 入队
//
// 客户侧用法：
//   1. 创建 ScreenRecorder，调 Start(cfg)（构造时给输出路径也可以）；
//   2. 设置 TcrSdk 的两个观察者：tcr_session_set_video_frame_observer /
//      tcr_session_set_remote_audio_frame_observer；
//   3. 视频帧回调：
//        软解帧（TCR_VIDEO_BUFFER_TYPE_I420）-> SoftVideoSource::Push(recorder, buf->buffer.i420, buf->timestamp_us)
//        硬解帧（TCR_VIDEO_BUFFER_TYPE_GPU） -> HardVideoSource::Push(recorder, buf->buffer.gpu,   buf->timestamp_us)
//        帧类型每一帧都可能变化（硬解出错中途会退回软解），所以回调里要按 buf->type 分支；
//      音频帧回调（TcrAudioFrame）-> recorder->PushAudio(frame.data, ...)。
//      Push* 只做"拷贝进队列"，不编码、不写盘、不等锁，可以在 SDK 回调线程里直接调用；
//      编码与写盘由 ScreenRecorder 内部的编码线程完成。
//   4. 停止：先取消两个 observer，再调 recorder->Stop()（等编码线程收尾、写完 MP4 尾）。
//
// 时间戳约定（与 TcrSdk 头文件契约一致）：
//   - 视频每帧播放时间 = frame.timestamp_us - t0（可变帧率）；
//   - 音频只用第一帧时间戳定位起点，之后 = 起点 + 累计样本数 / 采样率（逐帧时间戳只用于查断档）；
//   - t0 = 第一个视频帧与第一个音频帧时间戳的较小值；若 1 秒内只有一路到达，则以先到的一路为准。
//
// 依赖：FFmpeg 开发库（libavformat/libavcodec/libavutil/libswscale；macOS：brew install ffmpeg pkg-config，
// CMake 通过 pkg-config 查找，找不到时整个录制模块不参与编译 -DIMGUI_DEMO_ENABLE_RECORDER=OFF）。
// 注意：不要用 WebRTC 内置的 Chromium FFmpeg（只有解码器，没有 AAC 编码器和 MP4 封装器）。

#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "tcr_types.h"

class ScreenRecorder {
 public:
  struct Config {
    std::string output_path;  // 输出 MP4 路径
    int video_fps = 30;       // 仅作为编码器帧率提示，实际按每帧时间戳可变帧率封装
    int video_bitrate_kbps = 4000;
    int audio_bitrate_kbps = 128;
  };

  struct Stats {
    uint64_t video_frames = 0;       // 已编码的视频帧
    uint64_t audio_frames = 0;       // 已编码的音频帧
    uint64_t soft_video_frames = 0;  // 来自软解（I420）的帧
    uint64_t hard_video_frames = 0;  // 来自硬解（GPU 纹理）的帧
    uint64_t dropped_video = 0;
    uint64_t dropped_audio = 0;
    double duration_sec = 0;
    bool audio_silent = true;  // 录到的音频是否全程静音
    int64_t t0_us = 0;
    int64_t first_video_ts_us = 0;
    int64_t first_audio_ts_us = 0;
    int64_t last_video_ts_us = 0;
    int64_t last_audio_ts_us = 0;
    std::string error;
  };

  ScreenRecorder();
  ~ScreenRecorder();

  ScreenRecorder(const ScreenRecorder&) = delete;
  ScreenRecorder& operator=(const ScreenRecorder&) = delete;

  bool Start(const Config& cfg);

  // 在 SDK 回调线程里调用，只拷贝入队；不要在这里编码/写盘。
  // from_hard_source 仅用于统计"这一帧来自硬解还是软解"。
  bool PushVideoI420(const TcrI420Buffer& i420, int64_t timestamp_us, bool from_hard_source);
  bool PushAudio(const int16_t* data, int samples_per_channel, int sample_rate, int channels, int64_t timestamp_us);

  // 停止录制：等编码线程处理完队列、写完 MP4 尾并关闭文件。返回是否成功（看 stats().error）。
  bool Stop();

  Stats stats() const;
  bool is_recording() const { return recording_.load(std::memory_order_acquire); }

  struct Impl;  // 实现细节，定义在 screen_recorder.cpp

 private:
  std::unique_ptr<Impl> impl_;
  std::atomic<bool> recording_{false};
};
