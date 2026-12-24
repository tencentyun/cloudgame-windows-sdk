// video_source_soft.cpp - 软解视频帧（I420）进入录制
// 只做一件事：把 TcrI420Buffer 的三个平面交给 ScreenRecorder 入队拷贝。
// 帧数据只在 SDK 回调期间有效，所以这里必须拷贝（ScreenRecorder::PushVideoI420 内部完成）。

#include "video_source_soft.h"

bool SoftVideoSource::Push(ScreenRecorder& recorder, const TcrI420Buffer& i420, int64_t timestamp_us) {
  if (i420.width <= 0 || i420.height <= 0 || !i420.data_y || !i420.data_u || !i420.data_v) return false;
  return recorder.PushVideoI420(i420, timestamp_us, /*from_hard_source=*/false);
}
