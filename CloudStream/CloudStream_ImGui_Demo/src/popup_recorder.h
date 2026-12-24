#pragma once

// popup_recorder.h - 大流窗口（单实例 popup）的录制开关（ImGui Demo 示例）
//
// 把 TcrSdk 回调里的远端音视频帧录进一个 MP4：
//   - 视频回调按帧类型分流：软解 I420 -> video_source_soft，硬解 GPU 纹理 -> video_source_hard
//   - 音频回调（tcr_session_set_remote_audio_frame_observer）-> ScreenRecorder::PushAudio
//   - 编码/封装在 ScreenRecorder 自己的线程里，回调里只拷贝入队
// 本类只负责“开始/停止/状态”的生命周期和 observer 的挂载与摘除；编码封装见 screen_recorder.{h,cpp}。

#include <cstdint>
#include <string>

#include "tcr_c_api.h"

class ScreenRecorder;

class PopupRecorder {
 public:
  PopupRecorder();
  ~PopupRecorder();

  // 把 SDK 的远端音频帧回调挂到 session 上（开始录制时调用）。
  bool Attach(TcrSessionHandle session);
  // 摘掉音频回调（停止录制时调用；函数返回后不会再收到音频回调）。
  void Detach();

  bool is_recording() const;
  // 录制完成后的结果（供弹窗显示）：保存路径、视频/音频帧数、时长、是否静音、错误。
  std::string summary() const { return summary_; }
  std::string output_path() const { return output_path_; }
  // 最近一次 Start/Stop 是否失败（弹窗据此在底部显示 macOS 隔离属性处理提示）
  bool has_error() const { return has_error_; }

  // 以下由 App 在 SDK 回调里调用（只拷贝入队）。
  void PushVideo(const TcrVideoFrameBuffer& buf);
  void PushAudio(const TcrAudioFrame& frame);

  // 开始：生成本次文件名（带时间戳，不覆盖已有文件）并创建编码线程。
  bool Start();
  // 停止：等编码线程处理完队列、写完 MP4 尾，并生成 summary。
  void Stop();

 private:
  ScreenRecorder* recorder_ = nullptr;
  TcrAudioFrameObserver audio_observer_{};
  TcrSessionHandle session_ = nullptr;
  std::string output_path_;
  std::string summary_;
  bool has_error_ = false;
  uint64_t video_push_ok_ = 0;
  uint64_t audio_push_ok_ = 0;
  uint64_t video_push_failed_ = 0;
  uint64_t audio_push_failed_ = 0;
};
