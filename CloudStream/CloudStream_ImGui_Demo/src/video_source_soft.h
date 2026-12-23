#pragma once

// video_source_soft.h - 软解视频帧（I420）进入录制的实现
// 客户只用软解时，只拷 screen_recorder.* 与 video_source_soft.* 两个文件即可。
#include "screen_recorder.h"

class SoftVideoSource {
 public:
  // 在 TcrSdk 视频帧回调（软解 / I420）里调用。
  // 只把 Y/U/V 平面拷贝进录制队列（帧数据在回调返回后失效，必须拷贝）。
  // 返回 false 表示队列已满（编码跟不上），该帧被丢弃（计入 Stats.dropped_video）。
  static bool Push(ScreenRecorder& recorder, const TcrI420Buffer& i420, int64_t timestamp_us);
};
