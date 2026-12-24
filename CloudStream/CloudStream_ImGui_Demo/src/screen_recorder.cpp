// screen_recorder.cpp - 录制公共实现：入队 -> 编码线程 -> H.264/AAC -> MP4
//
// 线程模型：
//   SDK 音频回调线程 / SDK 视频解码线程  --Push*()-->  拷贝进队列（短临界区，立即返回）
//   录制编码线程：取队列 -> libx264 / AAC 编码 -> libavformat 写 MP4
// 队列都有上限，编码跟不上时丢弃新帧并计数（不阻塞 SDK 回调线程）。
//
// 时间戳（见 screen_recorder.h）：
//   视频 pts = timestamp_us - t0；音频 pts = first_audio_ts - t0 + 累计样本数/采样率。
//   t0 在音视频两路都到（或等待 1 秒后只有一路）时确定。

#include "screen_recorder.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <utility>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libavutil/samplefmt.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

namespace {

constexpr int kMaxVideoQueue = 30;             // ~1 秒 @30fps
constexpr int kMaxAudioQueue = 200;            // 200 x 10ms = 2 秒
constexpr int64_t kT0WaitUs = 1000000;         // 只有一路到达时最多等 1 秒
constexpr int64_t kVideoOnlyWaitUs = 1000000;  // 有视频无音频时最多等 1 秒，之后按纯视频文件开始封装
constexpr int kSilencePeakThreshold = 2;
// 输出音频统一为 48kHz 单声道 AAC：云端大流开头可能是 16kHz 单声道，随后切换到 48kHz；
// MP4 里一条 AAC 轨只能有一个 AudioSpecificConfig，所以录制端固定输出格式、把变化的输入重采样过来。
constexpr int kOutSampleRate = 48000;
constexpr int kOutChannels = 1;

int64_t SteadyNowUs() {
  return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

struct VideoItem {
  std::vector<uint8_t> y, u, v;  // stride 表示，按行拷贝
  int width = 0, height = 0;
  int stride_y = 0, stride_u = 0, stride_v = 0;
  int64_t timestamp_us = 0;
  bool from_hard = false;
};

struct AudioItem {
  std::vector<int16_t> samples;  // 交织
  int samples_per_channel = 0;
  int sample_rate = 0;
  int channels = 0;
  int64_t timestamp_us = 0;
};

}  // namespace

struct ScreenRecorder::Impl {
  Config cfg;
  mutable std::mutex mutex;
  std::condition_variable cv;
  bool stop = false;

  std::deque<VideoItem> video_q;
  std::deque<AudioItem> audio_q;

  // 以下由编码线程访问（stats 对外读取时加 mutex）
  Stats stats;
  int64_t t0_us = 0;
  bool t0_set = false;
  bool audio_started = false;
  bool has_first_video = false;
  bool has_first_audio = false;
  bool have_first_video_ts = false;
  bool have_first_audio_ts = false;
  int64_t first_video_ts_us = 0;
  int64_t first_audio_ts_us = 0;
  int64_t first_arrival_steady_us = 0;
  int64_t audio_cursor_us = 0;  // 下一段待编码音频相对 t0 的时间，按样本数累加
  int audio_sample_rate = 0;
  int audio_channels = 0;
  int64_t video_last_pts = -1;

  AVFormatContext* fmt = nullptr;
  AVStream* vst = nullptr;
  AVStream* ast = nullptr;
  AVCodecContext* venc = nullptr;
  AVCodecContext* aenc = nullptr;
  SwsContext* sws = nullptr;
  int sws_src_w = 0, sws_src_h = 0;
  AVFrame* vframe = nullptr;
  AVFrame* aframe = nullptr;
  AVPacket* pkt = nullptr;
  bool header_written = false;
  int64_t video_only_since_us = 0;
  bool video_only = false;

  SwrContext* swr = nullptr;
  int swr_in_rate = 0;
  int swr_in_channels = 0;
  std::vector<int16_t> audio_stage;  // 凑满 AAC 一帧（frame_size 个样本）再编码
  std::thread thread;

  void SetError(const std::string& e) {
    std::lock_guard<std::mutex> lk(mutex);
    if (stats.error.empty()) stats.error = e;
  }
};

namespace {

bool OpenMp4(ScreenRecorder::Impl* p) {
  int r = avformat_alloc_output_context2(&p->fmt, nullptr, "mp4", p->cfg.output_path.c_str());
  if (r < 0 || !p->fmt) {
    p->SetError("avformat_alloc_output_context2(mp4) failed");
    return false;
  }
  p->vst = avformat_new_stream(p->fmt, nullptr);
  p->ast = avformat_new_stream(p->fmt, nullptr);
  if (!p->vst || !p->ast) {
    p->SetError("avformat_new_stream failed");
    return false;
  }
  p->pkt = av_packet_alloc();
  return true;
}

bool OpenVideoEncoder(ScreenRecorder::Impl* p, int w, int h) {
  // 用软件 H.264（libx264）编码：软解/硬解两条路径共用同一封装，产出 MP4 通用。
  // 客户若要硬解零拷贝录制，可以把这里的输入换成 CVPixelBuffer -> VideoToolbox（h264_videotoolbox）或 D3D11VA。
  const AVCodec* codec = avcodec_find_encoder_by_name("libx264");
  if (!codec) codec = avcodec_find_encoder(AV_CODEC_ID_H264);
  if (!codec) {
    p->SetError("no H.264 encoder (libx264) available in FFmpeg");
    return false;
  }
  p->venc = avcodec_alloc_context3(codec);
  p->venc->width = w;
  p->venc->height = h;
  p->venc->pix_fmt = AV_PIX_FMT_YUV420P;
  p->venc->time_base = AVRational{1, 1000000};  // 微秒
  p->venc->framerate = AVRational{std::max(1, p->cfg.video_fps), 1};
  p->venc->gop_size = std::max(1, p->cfg.video_fps) * 2;
  p->venc->max_b_frames = 0;
  p->venc->bit_rate = (int64_t)std::max(500, p->cfg.video_bitrate_kbps) * 1000;
  AVDictionary* opts = nullptr;
  av_dict_set(&opts, "preset", "veryfast", 0);
  av_dict_set(&opts, "tune", "zerolatency", 0);
  int r = avcodec_open2(p->venc, codec, &opts);
  av_dict_free(&opts);
  if (r < 0) {
    {
      char b[128] = {0};
      av_strerror(r, b, sizeof(b));
      p->SetError(std::string("avcodec_open2(video) failed: ") + b);
    }
    return false;
  }
  p->vst->time_base = AVRational{1, 1000000};
  p->vst->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
  p->vst->codecpar->codec_id = AV_CODEC_ID_H264;
  p->vst->codecpar->format = AV_PIX_FMT_YUV420P;
  if (avcodec_parameters_from_context(p->vst->codecpar, p->venc) < 0) {
    p->SetError("avcodec_parameters_from_context(video) failed");
    return false;
  }
  p->vframe = av_frame_alloc();
  return true;
}

bool OpenAudioEncoder(ScreenRecorder::Impl* p) {
  const int sample_rate = kOutSampleRate;
  const int channels = kOutChannels;
  const AVCodec* codec = avcodec_find_encoder(AV_CODEC_ID_AAC);
  if (!codec) {
    p->SetError("no AAC encoder available in FFmpeg");
    return false;
  }
  p->aenc = avcodec_alloc_context3(codec);
  p->aenc->sample_rate = sample_rate;
  av_channel_layout_default(&p->aenc->ch_layout, channels);
  p->aenc->sample_fmt = AV_SAMPLE_FMT_FLTP;
  p->aenc->bit_rate = (int64_t)p->cfg.audio_bitrate_kbps * 1000;
  p->aenc->time_base = AVRational{1, 1000000};
  int r = avcodec_open2(p->aenc, codec, nullptr);
  if (r < 0) {
    {
      char b[128] = {0};
      av_strerror(r, b, sizeof(b));
      p->SetError(std::string("avcodec_open2(audio) failed: ") + b);
    }
    return false;
  }
  p->ast->time_base = AVRational{1, 1000000};
  p->ast->codecpar->codec_type = AVMEDIA_TYPE_AUDIO;
  p->ast->codecpar->codec_id = AV_CODEC_ID_AAC;
  if (avcodec_parameters_from_context(p->ast->codecpar, p->aenc) < 0) {
    p->SetError("avcodec_parameters_from_context(audio) failed");
    return false;
  }
  p->aframe = av_frame_alloc();
  p->audio_sample_rate = sample_rate;
  p->audio_channels = channels;
  return true;
}

bool WriteHeader(ScreenRecorder::Impl* p) {
  if (p->header_written) return true;
  if (p->fmt->oformat->flags & AVFMT_NOFILE) {
  } else if (avio_open(&p->fmt->pb, p->cfg.output_path.c_str(), AVIO_FLAG_WRITE) < 0) {
    p->SetError("avio_open failed: " + p->cfg.output_path);
    return false;
  }
  // 可变帧率下帧间隔不固定，mp4 默认 timescale 会让相邻帧取整到同一时间点（解码时报 non monotonically
  // increasing dts）；用 1/1000000（与 pts 单位一致）作为视频轨 timescale，保证每帧时间戳唯一。
  AVDictionary* mux_opts = nullptr;
  if (strcmp(p->fmt->oformat->name, "mp4") == 0 || strcmp(p->fmt->oformat->name, "mov") == 0) {
    av_dict_set(&mux_opts, "video_track_timescale", "1000000", 0);
  }
  int r = avformat_write_header(p->fmt, &mux_opts);
  av_dict_free(&mux_opts);
  if (r < 0) {
    char buf[128] = {0};
    av_strerror(r, buf, sizeof(buf));
    p->SetError(std::string("avformat_write_header failed: ") + buf);
    return false;
  }
  p->header_written = true;
  return true;
}

bool EncodeVideoFrame(ScreenRecorder::Impl* p, const VideoItem& v) {
  const int64_t pts_us = v.timestamp_us - p->t0_us;
  if (!p->venc) {
    if (!OpenVideoEncoder(p, v.width, v.height)) return false;
  }
  const int enc_w = p->venc->width;
  const int enc_h = p->venc->height;
  if (!p->sws || p->sws_src_w != v.width || p->sws_src_h != v.height) {
    if (p->sws) sws_freeContext(p->sws);
    if (p->swr) swr_free(&p->swr);
    p->sws = sws_getContext(v.width, v.height, AV_PIX_FMT_YUV420P, enc_w, enc_h, AV_PIX_FMT_YUV420P, SWS_BILINEAR,
                            nullptr, nullptr, nullptr);
    p->sws_src_w = v.width;
    p->sws_src_h = v.height;
  }
  if (!p->sws) return false;

  av_frame_unref(p->vframe);
  p->vframe->format = p->venc->pix_fmt;
  p->vframe->width = enc_w;
  p->vframe->height = enc_h;
  if (av_frame_get_buffer(p->vframe, 0) < 0) return false;

  const uint8_t* src_data[4] = {v.y.data(), v.u.data(), v.v.data(), nullptr};
  int src_linesize[4] = {v.stride_y, v.stride_u, v.stride_v, 0};
  sws_scale(p->sws, src_data, src_linesize, 0, v.height, p->vframe->data, p->vframe->linesize);

  int64_t pts = pts_us;
  if (pts <= p->video_last_pts) pts = p->video_last_pts + 1;
  p->video_last_pts = pts;
  p->vframe->pts = pts;

  int r = avcodec_send_frame(p->venc, p->vframe);
  if (r < 0) {
    p->SetError("avcodec_send_frame(video) failed");
    return false;
  }
  while (true) {
    av_packet_unref(p->pkt);
    r = avcodec_receive_packet(p->venc, p->pkt);
    if (r == AVERROR(EAGAIN) || r == AVERROR_EOF) break;
    if (r < 0) {
      p->SetError("avcodec_receive_packet(video) failed");
      return false;
    }
    av_packet_rescale_ts(p->pkt, p->venc->time_base, p->vst->time_base);
    p->pkt->stream_index = p->vst->index;
    if (av_interleaved_write_frame(p->fmt, p->pkt) < 0) {
      p->SetError("av_interleaved_write_frame(video) failed");
      return false;
    }
  }
  {
    std::lock_guard<std::mutex> lk(p->mutex);
    p->stats.video_frames++;
    if (v.from_hard)
      p->stats.hard_video_frames++;
    else
      p->stats.soft_video_frames++;
    p->stats.last_video_ts_us = v.timestamp_us;
  }
  return true;
}

void EncodeAudioStage(ScreenRecorder::Impl* p, bool drain) {
  if (!p->aenc) return;
  const int frame_samples = p->aenc->frame_size > 0 ? p->aenc->frame_size : 1024;
  const int channels = p->audio_channels;
  while (static_cast<int>(p->audio_stage.size()) >= frame_samples * channels) {
    av_frame_unref(p->aframe);
    p->aframe->format = AV_SAMPLE_FMT_FLTP;
    p->aframe->sample_rate = p->audio_sample_rate;
    av_channel_layout_default(&p->aframe->ch_layout, channels);
    p->aframe->nb_samples = frame_samples;
    if (av_frame_get_buffer(p->aframe, 0) < 0) {
      p->SetError("av_frame_get_buffer(audio) failed");
      return;
    }
    auto* out = reinterpret_cast<float* const*>(p->aframe->extended_data);
    for (int i = 0; i < frame_samples; ++i) {
      for (int c = 0; c < channels; ++c) {
        out[c][i] = static_cast<float>(p->audio_stage[(size_t)i * channels + c]) / 32768.0f;
      }
    }
    p->aframe->pts = p->audio_cursor_us;
    p->audio_stage.erase(p->audio_stage.begin(), p->audio_stage.begin() + (size_t)frame_samples * channels);
    p->audio_cursor_us += (int64_t)frame_samples * 1000000 / p->audio_sample_rate;
    int r = avcodec_send_frame(p->aenc, p->aframe);
    if (r < 0) {
      p->SetError("avcodec_send_frame(audio) failed");
      return;
    }
    while (true) {
      av_packet_unref(p->pkt);
      r = avcodec_receive_packet(p->aenc, p->pkt);
      if (r == AVERROR(EAGAIN) || r == AVERROR_EOF) break;
      if (r < 0) {
        p->SetError("avcodec_receive_packet(audio) failed");
        return;
      }
      av_packet_rescale_ts(p->pkt, p->aenc->time_base, p->ast->time_base);
      p->pkt->stream_index = p->ast->index;
      if (av_interleaved_write_frame(p->fmt, p->pkt) < 0) {
        p->SetError("av_interleaved_write_frame(audio) failed");
        return;
      }
    }
    std::lock_guard<std::mutex> lk(p->mutex);
    p->stats.audio_frames++;
  }
  if (drain && !p->audio_stage.empty()) {
    // 末尾不足一帧：补零凑满最后一帧（补完正好一整帧，循环会正常退出）
    p->audio_stage.resize((size_t)frame_samples * channels, 0);
    EncodeAudioStage(p, false);
  }
}

void HandleAudio(ScreenRecorder::Impl* p, AudioItem&& a) {
  if (!p->audio_started) {
    // 首帧视频之前到达的音频不写入文件，只计数（避免文件开头出现大段只有声音、没有画面）
    if (a.timestamp_us + 10000 < p->t0_us) {
      std::lock_guard<std::mutex> lk(p->mutex);
      p->stats.dropped_audio++;
      return;
    }
    p->audio_started = true;
    // 音频起点 = 第一帧（保留的）音频时间戳 - t0，之后只按累计样本数推算
    p->audio_cursor_us = a.timestamp_us - p->t0_us;
    if (p->audio_cursor_us < 0) p->audio_cursor_us = 0;
  }
  // 静音检测（只看 1/8 样本，与 SDK 日志阈值一致）
  int peak = 0;
  for (size_t i = 0; i < a.samples.size(); i += 8) {
    const int v = a.samples[i] < 0 ? -a.samples[i] : a.samples[i];
    if (v > peak) peak = v;
  }
  bool has_sound = peak > kSilencePeakThreshold;
  {
    std::lock_guard<std::mutex> lk(p->mutex);
    if (has_sound) p->stats.audio_silent = false;
    p->stats.last_audio_ts_us = a.timestamp_us;
  }
  if (!p->aenc) {
    if (!OpenAudioEncoder(p)) return;
  }
  if (a.sample_rate == kOutSampleRate && a.channels == kOutChannels) {
    // 已经是输出格式：直接进入待编码缓冲
    p->audio_stage.insert(p->audio_stage.end(), a.samples.begin(), a.samples.end());
  } else {
    // 输入格式与输出不同（云端中途切换采样率/声道数）：用 libswresample 重采样到 48kHz 单声道
    if (!p->swr || p->swr_in_rate != a.sample_rate || p->swr_in_channels != a.channels) {
      if (p->swr) swr_free(&p->swr);
      AVChannelLayout in_layout;
      av_channel_layout_default(&in_layout, a.channels);
      AVChannelLayout out_layout;
      av_channel_layout_default(&out_layout, kOutChannels);
      swr_alloc_set_opts2(&p->swr, &out_layout, AV_SAMPLE_FMT_S16, kOutSampleRate, &in_layout, AV_SAMPLE_FMT_S16,
                          a.sample_rate, 0, nullptr);
      av_channel_layout_uninit(&in_layout);
      av_channel_layout_uninit(&out_layout);
      if (!p->swr || swr_init(p->swr) < 0) {
        p->SetError("swr_init failed (unsupported audio format)");
        return;
      }
      p->swr_in_rate = a.sample_rate;
      p->swr_in_channels = a.channels;
    }
    const int in_samples = a.samples_per_channel;
    int out_cap = swr_get_out_samples(p->swr, in_samples);
    if (out_cap <= 0) out_cap = in_samples * 4 + 64;
    std::vector<int16_t> out((size_t)out_cap * kOutChannels);
    const uint8_t* in_planes[1] = {reinterpret_cast<const uint8_t*>(a.samples.data())};
    uint8_t* out_planes[1] = {reinterpret_cast<uint8_t*>(out.data())};
    int got = swr_convert(p->swr, out_planes, out_cap, in_planes, in_samples);
    if (got > 0) p->audio_stage.insert(p->audio_stage.end(), out.begin(), out.begin() + (size_t)got * kOutChannels);
  }
  EncodeAudioStage(p, false);
}

void EncodingLoop(ScreenRecorder::Impl* p) {
  if (!OpenMp4(p)) {
    p->stop = true;
    return;
  }
  // 封装头必须在音视频两个编码器都打开之后写：libavformat 的 mp4 muxer 需要 video/audio 流的
  // codecpar（宽高、采样率、声道数），而这些要等第一帧视频 / 第一帧音频到了才能确定。
  // 之前先到的帧先放在 pending 里，两个编码器都就绪后写头再按顺序编码。
  std::deque<VideoItem> pending_v;
  std::deque<AudioItem> pending_a;
  while (true) {
    VideoItem v;
    AudioItem a;
    bool have_v = false, have_a = false;
    bool draining = false;
    {
      std::unique_lock<std::mutex> lk(p->mutex);
      while (true) {
        // 决定 t0：两路都到齐，或等满 1 秒只有一路
        if (!p->t0_set) {
          if (p->have_first_video_ts && p->have_first_audio_ts) {
            // 视频帧要等首个关键帧，通常比首帧音频晚到（几百 ms ~ 1s+）。以第一帧视频的时间戳为起点，
            // 之前到达的音频属于“录制开始前的前置段”，在 HandleAudio 里丢弃，避免文件开头出现大段只有声音。
            p->t0_us = std::min(p->first_video_ts_us, p->first_audio_ts_us);
            p->t0_set = true;
          } else if (p->have_first_audio_ts && !p->have_first_video_ts &&
                     SteadyNowUs() - p->first_arrival_steady_us >= kT0WaitUs) {
            // 兜底：1 秒内没有视频帧（例如纯音频），以第一帧音频为起点
            p->t0_us = p->first_audio_ts_us;
            p->t0_set = true;
          } else if (p->have_first_video_ts && !p->have_first_audio_ts &&
                     SteadyNowUs() - p->first_arrival_steady_us >= kT0WaitUs) {
            p->t0_us = p->first_video_ts_us;
            p->t0_set = true;
          }
        }
        if (p->t0_set && (!p->video_q.empty() || !p->audio_q.empty())) break;
        if (p->stop) {
          draining = true;
          break;
        }
        p->cv.wait_for(lk, std::chrono::milliseconds(20));
      }
      if (!p->t0_set) {
        if (draining) break;
        continue;
      }
      if (!p->video_q.empty()) {
        v = std::move(p->video_q.front());
        p->video_q.pop_front();
        have_v = true;
      }
      if (!p->audio_q.empty()) {
        a = std::move(p->audio_q.front());
        p->audio_q.pop_front();
        have_a = true;
      }
      if (!have_v && !have_a && draining) break;
    }
    if (have_v) pending_v.push_back(std::move(v));
    if (have_a) pending_a.push_back(std::move(a));
    if (!p->header_written) {
      if (!p->venc && !pending_v.empty()) {
        if (!OpenVideoEncoder(p, pending_v.front().width, pending_v.front().height)) break;
      }
      if (!p->aenc && !pending_a.empty()) {
        if (!OpenAudioEncoder(p)) break;
      }
      // 音视频两路都就绪才写头；若只有视频且等待超过 kVideoOnlyWaitUs（例如远端没声音、没有播放设备），
      // 按纯视频文件开始封装，不能因为一直等音频而丢掉整个录像。
      if (p->venc && p->aenc) {
        if (!WriteHeader(p)) break;
      } else if (p->venc && !pending_v.empty()) {
        if (p->video_only_since_us == 0) p->video_only_since_us = SteadyNowUs();
        if (SteadyNowUs() - p->video_only_since_us < kVideoOnlyWaitUs) continue;
        p->video_only = true;
        if (!WriteHeader(p)) break;
      } else {
        continue;
      }
    }
    while (!pending_v.empty()) {
      if (!EncodeVideoFrame(p, pending_v.front())) {
        std::lock_guard<std::mutex> lk(p->mutex);
        p->stop = true;
        p->video_q.clear();
        p->audio_q.clear();
        pending_v.clear();
        pending_a.clear();
        break;
      }
      pending_v.pop_front();
    }
    while (!pending_a.empty()) {
      HandleAudio(p, std::move(pending_a.front()));
      pending_a.pop_front();
      if (!p->stats.error.empty()) break;
    }
    if (!p->stats.error.empty()) break;
  }
  // 收尾：冲刷编码器与封装器
  if (p->header_written) {
    if (p->aenc) {
      EncodeAudioStage(p, true);
      avcodec_send_frame(p->aenc, nullptr);
      while (true) {
        av_packet_unref(p->pkt);
        int r = avcodec_receive_packet(p->aenc, p->pkt);
        if (r < 0) break;
        av_packet_rescale_ts(p->pkt, p->aenc->time_base, p->ast->time_base);
        p->pkt->stream_index = p->ast->index;
        av_interleaved_write_frame(p->fmt, p->pkt);
      }
    }
    if (p->venc) {
      avcodec_send_frame(p->venc, nullptr);
      while (true) {
        av_packet_unref(p->pkt);
        int r = avcodec_receive_packet(p->venc, p->pkt);
        if (r < 0) break;
        av_packet_rescale_ts(p->pkt, p->venc->time_base, p->vst->time_base);
        p->pkt->stream_index = p->vst->index;
        av_interleaved_write_frame(p->fmt, p->pkt);
      }
    }
    av_write_trailer(p->fmt);
  }
  if (p->fmt) {
    if (p->fmt->pb) avio_closep(&p->fmt->pb);
    avformat_free_context(p->fmt);
    p->fmt = nullptr;
  }
  if (p->venc) avcodec_free_context(&p->venc);
  if (p->aenc) avcodec_free_context(&p->aenc);
  if (p->vframe) av_frame_free(&p->vframe);
  if (p->aframe) av_frame_free(&p->aframe);
  if (p->pkt) av_packet_free(&p->pkt);
  if (p->sws) sws_freeContext(p->sws);
  if (p->swr) swr_free(&p->swr);
}

}  // namespace

ScreenRecorder::ScreenRecorder() : impl_(new Impl()) {}

ScreenRecorder::~ScreenRecorder() {
  if (is_recording()) Stop();
}

bool ScreenRecorder::Start(const Config& cfg) {
  if (recording_.load()) return false;
  if (cfg.output_path.empty()) {
    impl_->stats.error = "output_path is empty";
    return false;
  }
  impl_->cfg = cfg;
  impl_->stop = false;
  impl_->t0_set = false;
  impl_->audio_started = false;
  impl_->have_first_video_ts = false;
  impl_->have_first_audio_ts = false;
  impl_->first_arrival_steady_us = 0;
  impl_->audio_cursor_us = 0;
  impl_->audio_sample_rate = 0;
  impl_->audio_channels = 0;
  impl_->video_last_pts = -1;
  impl_->header_written = false;
  impl_->video_only_since_us = 0;
  impl_->video_only = false;
  impl_->audio_stage.clear();
  impl_->video_q.clear();
  impl_->audio_q.clear();
  impl_->stats = Stats();
  recording_.store(true, std::memory_order_release);
  impl_->thread = std::thread([this]() { EncodingLoop(impl_.get()); });
  return true;
}

bool ScreenRecorder::PushVideoI420(const TcrI420Buffer& i420, int64_t timestamp_us, bool from_hard_source) {
  if (!recording_.load(std::memory_order_acquire)) return false;
  if (!i420.data_y || !i420.data_u || !i420.data_v || i420.width <= 0 || i420.height <= 0) return false;
  Impl* p = impl_.get();
  {
    std::lock_guard<std::mutex> lk(p->mutex);
    if (p->stop || static_cast<int>(p->video_q.size()) >= kMaxVideoQueue) {
      p->stats.dropped_video++;
      return false;
    }
    VideoItem v;
    v.width = i420.width;
    v.height = i420.height;
    v.stride_y = i420.stride_y;
    v.stride_u = i420.stride_u;
    v.stride_v = i420.stride_v;
    v.timestamp_us = timestamp_us;
    v.from_hard = from_hard_source;
    const int ch = (i420.height + 1) / 2;
    v.y.resize((size_t)i420.stride_y * i420.height);
    v.u.resize((size_t)i420.stride_u * ch);
    v.v.resize((size_t)i420.stride_v * ch);
    std::memcpy(v.y.data(), i420.data_y, v.y.size());
    std::memcpy(v.u.data(), i420.data_u, v.u.size());
    std::memcpy(v.v.data(), i420.data_v, v.v.size());
    if (!p->have_first_video_ts) {
      p->have_first_video_ts = true;
      p->first_video_ts_us = timestamp_us;
      if (p->first_arrival_steady_us == 0) p->first_arrival_steady_us = SteadyNowUs();
      p->stats.first_video_ts_us = timestamp_us;
    }
    p->video_q.push_back(std::move(v));
  }
  p->cv.notify_one();
  return true;
}

bool ScreenRecorder::PushAudio(const int16_t* data, int samples_per_channel, int sample_rate, int channels,
                               int64_t timestamp_us) {
  if (!recording_.load(std::memory_order_acquire)) return false;
  if (!data || samples_per_channel <= 0 || sample_rate <= 0 || channels <= 0) return false;
  Impl* p = impl_.get();
  {
    std::lock_guard<std::mutex> lk(p->mutex);
    if (p->stop || static_cast<int>(p->audio_q.size()) >= kMaxAudioQueue || p->video_only) {
      p->stats.dropped_audio++;
      return false;
    }
    AudioItem a;
    a.samples.assign(data, data + (size_t)samples_per_channel * channels);
    a.samples_per_channel = samples_per_channel;
    a.sample_rate = sample_rate;
    a.channels = channels;
    a.timestamp_us = timestamp_us;
    if (!p->have_first_audio_ts) {
      p->have_first_audio_ts = true;
      p->first_audio_ts_us = timestamp_us;
      if (p->first_arrival_steady_us == 0) p->first_arrival_steady_us = SteadyNowUs();
      p->stats.first_audio_ts_us = timestamp_us;
    }
    p->audio_q.push_back(std::move(a));
  }
  p->cv.notify_one();
  return true;
}

bool ScreenRecorder::Stop() {
  if (!recording_.load(std::memory_order_acquire)) return false;
  Impl* p = impl_.get();
  {
    std::lock_guard<std::mutex> lk(p->mutex);
    p->stop = true;
  }
  p->cv.notify_all();
  if (p->thread.joinable()) p->thread.join();
  recording_.store(false, std::memory_order_release);
  Stats s = stats();
  return s.error.empty();
}

ScreenRecorder::Stats ScreenRecorder::stats() const {
  Impl* p = impl_.get();
  std::lock_guard<std::mutex> lk(p->mutex);
  Stats s = p->stats;
  s.t0_us = p->t0_us;
  double dur = 0;
  if (s.last_video_ts_us > 0 && s.first_video_ts_us > 0)
    dur = std::max(dur, (s.last_video_ts_us - s.first_video_ts_us) / 1e6);
  if (s.last_audio_ts_us > 0 && s.first_audio_ts_us > 0)
    dur = std::max(dur, (s.last_audio_ts_us - s.first_audio_ts_us) / 1e6);
  s.duration_sec = dur;
  return s;
}
