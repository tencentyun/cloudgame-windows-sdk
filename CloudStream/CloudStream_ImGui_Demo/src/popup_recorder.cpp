#include "popup_recorder.h"

// 录制依赖系统 FFmpeg：构建时没有找到 FFmpeg（未定义 IMGUI_DEMO_ENABLE_RECORDER）时，
// 录制按钮仍显示，但开始录制会提示不可用（见 Start()）。
#ifndef IMGUI_DEMO_ENABLE_RECORDER
bool PopupRecorder::Start() {
  summary_ =
      "recording is not available: built without FFmpeg (pkg-config "
      "libavformat/libavcodec/libavutil/libswscale/libswresample)";
  return false;
}
void PopupRecorder::Stop() {}
void PopupRecorder::Detach() {}
bool PopupRecorder::Attach(TcrSessionHandle) { return false; }
bool PopupRecorder::is_recording() const { return false; }
void PopupRecorder::PushVideo(const TcrVideoFrameBuffer&) {}
void PopupRecorder::PushAudio(const TcrAudioFrame&) {}
PopupRecorder::PopupRecorder() = default;
PopupRecorder::~PopupRecorder() = default;
#else

#  include <chrono>
#  include <cstdio>
#  include <ctime>
#  include <vector>

#  include "logger.h"
#  include "screen_recorder.h"
#  include "video_source_hard.h"
#  include "video_source_soft.h"

#  if defined(_WIN32)
#    include <direct.h>
#    include <windows.h>
#  elif defined(__APPLE__)
#    include <limits.h>
#    include <mach-o/dyld.h>
#    include <stdlib.h>
#    include <sys/stat.h>
#  else
#    include <sys/stat.h>
#    include <unistd.h>
#  endif

namespace {

void EnsureDir(const std::string& dir) {
#  if defined(_WIN32)
  _mkdir(dir.c_str());
#  else
  mkdir(dir.c_str(), 0755);
#  endif
}

// 录制文件放在可执行文件目录下的 recordings/，文件名带时间戳，不覆盖旧文件
std::string ExecutableDir() {
#  if defined(_WIN32)
  char buf[1024] = {0};
  DWORD n = GetModuleFileNameA(nullptr, buf, (DWORD)sizeof(buf));
  if (n > 0 && n < sizeof(buf)) {
    std::string p(buf, n);
    size_t slash = p.find_last_of("\\/");
    if (slash != std::string::npos) return p.substr(0, slash);
  }
  return ".";
#  elif defined(__APPLE__)
  uint32_t size = 0;
  _NSGetExecutablePath(nullptr, &size);
  std::vector<char> buf(size + 1, 0);
  if (_NSGetExecutablePath(buf.data(), &size) == 0) {
    char resolved[1024] = {0};
    if (realpath(buf.data(), resolved)) {
      std::string p(resolved);
      size_t slash = p.find_last_of('/');
      if (slash != std::string::npos) return p.substr(0, slash);
    }
  }
  return ".";
#  else
  char exe[1024] = {0};
  ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (n > 0) {
    std::string p(exe, (size_t)n);
    size_t slash = p.find_last_of('/');
    if (slash != std::string::npos) return p.substr(0, slash);
  }
  return ".";
#  endif
}

std::string MakeOutputPath() {
  std::string dir = ExecutableDir() + "/recordings";
  EnsureDir(dir);
  std::time_t t = std::time(nullptr);
  std::tm tmv{};
#  if defined(_WIN32)
  localtime_s(&tmv, &t);
#  else
  localtime_r(&t, &tmv);
#  endif
  char name[128];
  snprintf(name, sizeof(name), "record_%04d%02d%02d_%02d%02d%02d.mp4", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
           tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
  std::string base = dir + "/" + name;
  std::string path = base;
  for (int i = 1; i < 100; ++i) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) break;
    fclose(f);
    path = base.substr(0, base.size() - 4) + "_" + std::to_string(i) + ".mp4";
  }
  return path;
}

void OnAudioFrame(void* user_data, const TcrAudioFrame* frame) {
  PopupRecorder* self = static_cast<PopupRecorder*>(user_data);
  if (!self || !frame) return;
  self->PushAudio(*frame);
}

}  // namespace

PopupRecorder::PopupRecorder() = default;

PopupRecorder::~PopupRecorder() {
  if (recorder_) {
    Detach();
    if (recorder_->is_recording()) recorder_->Stop();
    delete recorder_;
    recorder_ = nullptr;
  }
}

bool PopupRecorder::Attach(TcrSessionHandle session) {
  session_ = session;
  if (!session) return false;
  audio_observer_ = tcr_audio_frame_observer_default();
  audio_observer_.user_data = this;
  audio_observer_.on_frame = &OnAudioFrame;
  return tcr_session_set_remote_audio_frame_observer(session, &audio_observer_);
}

void PopupRecorder::Detach() {
  if (session_) {
    tcr_session_set_remote_audio_frame_observer(static_cast<TcrSessionHandle>(session_), nullptr);
    session_ = nullptr;
  }
}

bool PopupRecorder::is_recording() const { return recorder_ && recorder_->is_recording(); }

void PopupRecorder::PushVideo(const TcrVideoFrameBuffer& buf) {
  if (!recorder_ || !recorder_->is_recording()) return;
  bool ok = false;
  if (buf.type == TCR_VIDEO_BUFFER_TYPE_I420) {
    ok = SoftVideoSource::Push(*recorder_, buf.buffer.i420, buf.timestamp_us);
  } else if (buf.type == TCR_VIDEO_BUFFER_TYPE_GPU) {
    ok = HardVideoSource::Push(*recorder_, buf.buffer.gpu, buf.timestamp_us);
  }
  if (ok)
    video_push_ok_++;
  else
    video_push_failed_++;
}

void PopupRecorder::PushAudio(const TcrAudioFrame& frame) {
  if (!recorder_ || !recorder_->is_recording()) return;
  if (recorder_->PushAudio(frame.data, frame.samples_per_channel, frame.sample_rate, frame.channels,
                           frame.timestamp_us)) {
    audio_push_ok_++;
  } else {
    audio_push_failed_++;
  }
}

bool PopupRecorder::Start() {
  if (is_recording()) return false;
  delete recorder_;
  recorder_ = new ScreenRecorder();
  ScreenRecorder::Config cfg;
  output_path_ = MakeOutputPath();
  cfg.output_path = output_path_;
  cfg.video_fps = 30;
  cfg.video_bitrate_kbps = 4000;
  cfg.audio_bitrate_kbps = 128;
  if (!recorder_->Start(cfg)) {
    summary_ = "start failed: " + output_path_;
    has_error_ = true;
    delete recorder_;
    recorder_ = nullptr;
    return false;
  }
  has_error_ = false;
  video_push_failed_ = 0;
  audio_push_failed_ = 0;
  video_push_ok_ = 0;
  audio_push_ok_ = 0;
  LOG_INFO("App", "Recording started: %s", output_path_.c_str());
  return true;
}

void PopupRecorder::Stop() {
  if (!recorder_) return;
  const bool ok = recorder_->Stop();
  ScreenRecorder::Stats s = recorder_->stats();
  has_error_ = !ok || !s.error.empty();
  char buf[1024];
  const double v_dur =
      s.last_video_ts_us > 0 && s.first_video_ts_us > 0 ? (s.last_video_ts_us - s.first_video_ts_us) / 1e6 : 0.0;
  const double a_dur =
      s.last_audio_ts_us > 0 && s.first_audio_ts_us > 0 ? (s.last_audio_ts_us - s.first_audio_ts_us) / 1e6 : 0.0;
  snprintf(buf, sizeof(buf),
           "path: %s\nvideo: %llu frames (soft %llu / hard %llu, %.2fs)\naudio: %llu frames (%.2fs), %s\ndropped: "
           "video %llu, audio %llu%s%s",
           output_path_.c_str(), (unsigned long long)s.video_frames, (unsigned long long)s.soft_video_frames,
           (unsigned long long)s.hard_video_frames, v_dur, (unsigned long long)s.audio_frames, a_dur,
           s.audio_silent ? "SILENT (no sound recorded)" : "has sound", (unsigned long long)s.dropped_video,
           (unsigned long long)s.dropped_audio, s.error.empty() ? "" : "\nerror: ", s.error.c_str());
  summary_ += "\npushed: video ok=" + std::to_string(video_push_ok_) + " failed=" + std::to_string(video_push_failed_) +
              ", audio ok=" + std::to_string(audio_push_ok_) + " failed=" + std::to_string(audio_push_failed_);
  summary_ = buf;
  LOG_INFO("App", "Recording stopped: %s", summary_.c_str());
  delete recorder_;
  recorder_ = nullptr;
}
#endif  // IMGUI_DEMO_ENABLE_RECORDER
