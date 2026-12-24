# Release Notes

<!-- FORMAT_VERSION: 1.0 -->

---
## [1.37.1] - 2026-12-24

### Features
- 新增远端音频帧回调接口 tcr_session_set_remote_audio_frame_observer：
- 1. 可将解码后的远端音频 PCM 数据旁路回调给应用，SDK 照常本地播放，适用于音画同步录制等场景。
- 2. 回调提供与视频帧同一时钟的呈现时间戳，便于把音视频写入同一时间轴。
- 3. ImGui Demo 新增屏幕与音频录制功能。

### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.37.1-20261224-f5bc43ac.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.37.1-20261224-f5bc43ac.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.37.1-20261224-f5bc43ac.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.37.1-20261224-f5bc43ac.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.37.1-20261224-f5bc43ac.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.37.1-20261224-f5bc43ac.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.37.1-20261224-f5bc43ac.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.37.1-20261224-f5bc43ac.zip) |

---
## [1.36.1] - 2026-12-14

### Features
- TcrMicrophoneConfig 新增麦克风开关：
- 1. echo_cancellation / noise_suppression / noise_suppression_level / auto_gain_control / high_pass_filter：软件回声消除、降噪（含强度）、自动增益、高通滤波，默认全部关闭。
- 2. raw_capture（仅 Windows）：绕过系统音频增强，直接采集原始音频，用于排查人声发闷、高频被吞的问题。
- 3. opus_music_mode：上行 Opus 切换到音乐模式，保留更多高频与动态范围，适合唱歌、音乐场景。
- 4. audio_dump：开启后将采集、上行处理后与编码后的音频落盘，便于问题定位。


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.36.1-20261214-cd4f1fe7.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.36.1-20261214-cd4f1fe7.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.36.1-20261214-cd4f1fe7.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.36.1-20261214-cd4f1fe7.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.36.1-20261214-cd4f1fe7.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.36.1-20261214-cd4f1fe7.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.36.1-20261214-cd4f1fe7.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.36.1-20261214-cd4f1fe7.zip) |

---
## [1.35.3] - 2026-12-07

### Bugfix
- 修复 Windows 端麦克风上行音频被限制在 16kHz、对端听感发闷的问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.35.3-20261207-f79437dc.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.35.3-20261207-f79437dc.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.35.3-20261207-f79437dc.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.35.3-20261207-f79437dc.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.35.3-20261207-f79437dc.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.35.3-20261207-f79437dc.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.35.3-20261207-f79437dc.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.35.3-20261207-f79437dc.zip) |

---
## [1.35.2] - 2026-12-03

### Bugfix
- 修复 WebRTC 底层建连统计在连接销毁后丢失的问题：网络切换或 ICE 重协商后的连接质量统计更准确。
- 修复部分网络环境下建连偶发失败或频繁重连的问题。


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.35.2-20261203-043b8b90.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.35.2-20261203-043b8b90.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.35.2-20261203-043b8b90.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.35.2-20261203-043b8b90.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.35.2-20261203-043b8b90.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.35.2-20261203-043b8b90.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.35.2-20261203-043b8b90.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.35.2-20261203-043b8b90.zip) |

---
## [1.35.1] - 2026-11-28

### Bugfix
- 修复 Windows 下使用虚拟录音设备时，上行音频被系统回声消除误处理导致音质异常的问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.35.1-20261128-43d736c4.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.35.1-20261128-43d736c4.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.35.1-20261128-43d736c4.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.35.1-20261128-43d736c4.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.35.1-20261128-43d736c4.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.35.1-20261128-43d736c4.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.35.1-20261128-43d736c4.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.35.1-20261128-43d736c4.zip) |

---
## [1.35.0] - 2026-11-12

### Bugfix
- 修复 Windows 端解码时偶发内存分配失败导致进程退出的问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.35.0-20261112-41f0cb4b.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.35.0-20261112-41f0cb4b.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.35.0-20261112-41f0cb4b.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.35.0-20261112-41f0cb4b.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.35.0-20261112-41f0cb4b.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.35.0-20261112-41f0cb4b.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.35.0-20261112-41f0cb4b.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.35.0-20261112-41f0cb4b.zip) |

---
## [1.34.2] - 2026-11-05

### Bugfix
- 修复 Windows 端停止音频播放/采集时偶发崩溃的问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.34.2-20261105-c2f7f9b3.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.34.2-20261105-c2f7f9b3.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.34.2-20261105-c2f7f9b3.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.34.2-20261105-c2f7f9b3.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.34.2-20261105-c2f7f9b3.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.34.2-20261105-c2f7f9b3.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.34.2-20261105-c2f7f9b3.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.34.2-20261105-c2f7f9b3.zip) |

---
## [1.34.1] - 2026-10-29

### Bugfix
- 修复连接初期切流请求可能被忽略的问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.34.1-20261029-5c8bc412.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.34.1-20261029-5c8bc412.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.34.1-20261029-5c8bc412.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.34.1-20261029-5c8bc412.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.34.1-20261029-5c8bc412.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.34.1-20261029-5c8bc412.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.34.1-20261029-5c8bc412.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.34.1-20261029-5c8bc412.zip) |

---
## [1.34.0] - 2026-10-28

### Features
- 新增 tcr_session_access_multi_stream_ex，连接多实例时可直接指定默认出流实例

### Bugfix
- 修复多路小流场景下 D3D11 渲染异常；修正 access 请求中 request_id 的生成时机


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.34.0-20261028-d01936ec.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.34.0-20261028-d01936ec.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.34.0-20261028-d01936ec.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.34.0-20261028-d01936ec.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.34.0-20261028-d01936ec.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.34.0-20261028-d01936ec.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.34.0-20261028-d01936ec.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.34.0-20261028-d01936ec.zip) |

---
## [1.33.0] - 2026-10-22

### Features
- SERVER_STREAMING_STARTED 事件新增关联数据


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.33.0-20261022-a3a22f6a.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.33.0-20261022-a3a22f6a.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.33.0-20261022-a3a22f6a.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.33.0-20261022-a3a22f6a.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.33.0-20261022-a3a22f6a.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.33.0-20261022-a3a22f6a.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.33.0-20261022-a3a22f6a.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.33.0-20261022-a3a22f6a.zip) |

---
## [1.32.2] - 2026-10-20

### Bugfix
- 修复长时间运行的崩溃问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.32.2-20261020-3d6ab1bd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.32.2-20261020-3d6ab1bd.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.32.2-20261020-3d6ab1bd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.32.2-20261020-3d6ab1bd.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.32.2-20261020-3d6ab1bd.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.32.2-20261020-3d6ab1bd.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.32.2-20261020-3d6ab1bd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.32.2-20261020-3d6ab1bd.zip) |

---
## [1.32.0] - 2026-10-16

### Features
- CLIENT_STATS 事件补充接入节点与推流节点信息，完善性能统计字段说明


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.32.0-20261016-a9fd68f0.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.32.0-20261016-a9fd68f0.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.32.0-20261016-a9fd68f0.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.32.0-20261016-a9fd68f0.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.32.0-20261016-a9fd68f0.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.32.0-20261016-a9fd68f0.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.32.0-20261016-a9fd68f0.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.32.0-20261016-a9fd68f0.zip) |

---
## [1.31.1] - 2026-10-15

### Bugfix
- 修复开启本地摄像头时关闭会话偶发的崩溃 & 修复由于内存泄露导致的崩溃问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.31.1-20261015-9ab7d5c4.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.31.1-20261015-9ab7d5c4.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.31.1-20261015-9ab7d5c4.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.31.1-20261015-9ab7d5c4.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.31.1-20261015-9ab7d5c4.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.31.1-20261015-9ab7d5c4.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.31.1-20261015-9ab7d5c4.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.31.1-20261015-9ab7d5c4.zip) |

---
## [1.31.0] - 2026-10-12

### Bugfix
- 修复退出会话阶段可能出现的崩溃


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.31.0-20261012-afd912c9.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.31.0-20261012-afd912c9.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.31.0-20261012-afd912c9.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.31.0-20261012-afd912c9.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.31.0-20261012-afd912c9.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.31.0-20261012-afd912c9.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.31.0-20261012-afd912c9.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.31.0-20261012-afd912c9.zip) |

---
## [1.30.2] - 2026-09-28

### Bugfix
- 修复崩溃问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.30.2-20260928-e4e804ed.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.30.2-20260928-e4e804ed.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.30.2-20260928-e4e804ed.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.30.2-20260928-e4e804ed.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.30.2-20260928-e4e804ed.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.30.2-20260928-e4e804ed.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.30.2-20260928-e4e804ed.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.30.2-20260928-e4e804ed.zip) |

---
## [1.30.1] - 2026-09-20

### Features
- 补充切流质量指标上报


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.30.1-20260920-17b49979.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.30.1-20260920-17b49979.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.30.1-20260920-17b49979.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.30.1-20260920-17b49979.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.30.1-20260920-17b49979.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.30.1-20260920-17b49979.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.30.1-20260920-17b49979.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.30.1-20260920-17b49979.zip) |

---
## [1.30.0] - 2026-09-20

### Bugfix
- feat: 滚轮事件新增带云端坐标和分辨率的 _ex 接口


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.30.0-20260920-e5a5d95e.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.30.0-20260920-e5a5d95e.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.30.0-20260920-e5a5d95e.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.30.0-20260920-e5a5d95e.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.30.0-20260920-e5a5d95e.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.30.0-20260920-e5a5d95e.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.30.0-20260920-e5a5d95e.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.30.0-20260920-e5a5d95e.zip) |

---
## [1.29.3] - 2026-09-19

### Bugfix
- fix: 移除鼠标滚轮 delta 的 ±1 钳制


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.29.3-20260919-d788b549.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.29.3-20260919-d788b549.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.29.3-20260919-d788b549.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.29.3-20260919-d788b549.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.29.3-20260919-d788b549.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.29.3-20260919-d788b549.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.29.3-20260919-d788b549.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.29.3-20260919-d788b549.zip) |

---
## [1.29.2] - 2026-09-16

### Bugfix
- 修复崩溃问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.29.2-20260916-fcb90491.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.29.2-20260916-fcb90491.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.29.2-20260916-fcb90491.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.29.2-20260916-fcb90491.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.29.2-20260916-fcb90491.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.29.2-20260916-fcb90491.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.29.2-20260916-fcb90491.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.29.2-20260916-fcb90491.zip) |

---
## [1.29.1] - 2026-09-15

### Bugfix
- 修复崩溃问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.29.1-20260915-46ae2cd7.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.29.1-20260915-46ae2cd7.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.29.1-20260915-46ae2cd7.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.29.1-20260915-46ae2cd7.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.29.1-20260915-46ae2cd7.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.29.1-20260915-46ae2cd7.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.29.1-20260915-46ae2cd7.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.29.1-20260915-46ae2cd7.zip) |

---
## [1.29.0] - 2026-07-20

### Features
- 新增本地音频播放控制接口


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.29.0-20260720-b40dd82b.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.29.0-20260720-b40dd82b.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.29.0-20260720-b40dd82b.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.29.0-20260720-b40dd82b.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.29.0-20260720-b40dd82b.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.29.0-20260720-b40dd82b.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.29.0-20260720-b40dd82b.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.29.0-20260720-b40dd82b.zip) |

---
## [1.28.6] - 2026-07-17

### Bugfix
- 1.28.6


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.28.6-20260717-8f447101.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.28.6-20260717-8f447101.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.28.6-20260717-8f447101.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.28.6-20260717-8f447101.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.28.6-20260717-8f447101.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.28.6-20260717-8f447101.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.28.6-20260717-8f447101.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.28.6-20260717-8f447101.zip) |

---
## [1.28.0] - 2026-07-14

### Features
- 新增接口tcr_video_frame_convert_to_bgra


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.28.0-20260714-96147624.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.28.0-20260714-96147624.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.28.0-20260714-96147624.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.28.0-20260714-96147624.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.28.0-20260714-96147624.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.28.0-20260714-96147624.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.28.0-20260714-96147624.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.28.0-20260714-96147624.zip) |

---
## [1.27.1] - 2026-07-09

### Bugfix
- 解决批量操作失败的问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.27.1-20260709-d38ebca8.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.27.1-20260709-d38ebca8.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.27.1-20260709-d38ebca8.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.27.1-20260709-d38ebca8.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.27.1-20260709-d38ebca8.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.27.1-20260709-d38ebca8.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.27.1-20260709-d38ebca8.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.27.1-20260709-d38ebca8.zip) |

---
## [1.27.0] - 2026-07-02

### Features
- 新增给云桌面场景使用的自定义数据通道接口	cr_session_create_data_channel_with_label


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.27.0-20260702-e58b0c20.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.27.0-20260702-e58b0c20.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.27.0-20260702-e58b0c20.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.27.0-20260702-e58b0c20.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.27.0-20260702-cf9c7377.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.27.0-20260702-cf9c7377.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.27.0-20260702-cf9c7377.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.27.0-20260702-cf9c7377.zip) |

---
## [1.26.0] - 2026-06-26

### Features
- 新增接口tcr_video_frame_convert_to_bgra和tcr_bgra_buffer_free


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.26.0-20260626-77f420bf.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.26.0-20260626-77f420bf.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.26.0-20260626-77f420bf.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.26.0-20260626-77f420bf.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.26.0-20260626-77f420bf.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.26.0-20260626-77f420bf.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.26.0-20260626-77f420bf.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.26.0-20260626-77f420bf.zip) |

---
## [1.25.4] - 2026-06-22

### Features
- 新增 TOKEN_EXPIRED 事件，支持云端实例Token过期通知


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.25.4-20260622-0d381f43.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.25.4-20260622-0d381f43.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.25.4-20260622-0d381f43.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.25.4-20260622-0d381f43.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.25.4-20260622-0d381f43.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.25.4-20260622-0d381f43.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.25.4-20260622-0d381f43.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.25.4-20260622-0d381f43.zip) |

---
## [1.25.3] - 2026-05-25

### Features
- 将群控接口从 AndroidInstance 迁移到 Session 以解决多session情况下设置群控列表的问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.25.3-20260525-e738308a.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.25.3-20260525-e738308a.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.25.3-20260525-e738308a.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.25.3-20260525-e738308a.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.25.3-20260525-e738308a.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.25.3-20260525-e738308a.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.25.3-20260525-e738308a.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.25.3-20260525-e738308a.zip) |

---
## [1.25.2] - 2026-05-20

### Features
- 优化触控、键鼠数据通道传输策略，降低输入延迟


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.25.2-20260520-8e868967.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.25.2-20260520-8e868967.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.25.2-20260520-8e868967.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.25.2-20260520-8e868967.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.25.2-20260520-8e868967.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.25.2-20260520-8e868967.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.25.2-20260520-8e868967.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.25.2-20260520-8e868967.zip) |

---
## [1.25.0] - 2026-05-08

### Features
- 支持网络探测与连接优化功能


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.25.0-20260508-52c85f4d.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.25.0-20260508-52c85f4d.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.25.0-20260508-52c85f4d.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.25.0-20260508-52c85f4d.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.25.0-20260508-52c85f4d.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.25.0-20260508-52c85f4d.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.25.0-20260508-52c85f4d.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.25.0-20260508-52c85f4d.zip) |

---
## [1.24.1] - 2026-05-06

### Features
- 完善链路监控提升问题定位效率


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.24.1-20260506-2c3077da.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.24.1-20260506-2c3077da.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.24.1-20260506-2c3077da.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.24.1-20260506-2c3077da.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.24.1-20260506-2c3077da.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.24.1-20260506-2c3077da.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.24.1-20260506-2c3077da.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.24.1-20260506-2c3077da.zip) |

---
## [1.24.0] - 2026-04-30

### Features
- 小流首帧耗时优化


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.24.0-20260430-ce9991d4.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.24.0-20260430-ce9991d4.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.24.0-20260430-ce9991d4.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.24.0-20260430-ce9991d4.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.24.0-20260430-ce9991d4.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.24.0-20260430-ce9991d4.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.24.0-20260430-ce9991d4.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.24.0-20260430-ce9991d4.zip) |

---
## [1.23.9] - 2026-04-28

### Features
- 优化长链接未建立场景在的小流首帧耗时


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.23.9-20260428-ebe87a74.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.23.9-20260428-ebe87a74.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.23.9-20260428-ebe87a74.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.23.9-20260428-ebe87a74.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.23.9-20260428-ebe87a74.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.23.9-20260428-ebe87a74.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.23.9-20260428-ebe87a74.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.23.9-20260428-ebe87a74.zip) |

---
## [1.23.8] - 2026-04-27

### Bugfix
- 修复小流切换多实例时个别实例没有出流问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.23.8-20260427-88a6b940.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.23.8-20260427-88a6b940.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.23.8-20260427-88a6b940.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.23.8-20260427-88a6b940.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.23.8-20260427-88a6b940.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.23.8-20260427-88a6b940.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.23.8-20260427-88a6b940.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.23.8-20260427-88a6b940.zip) |

---
## [1.23.7] - 2026-04-26

### Features
- 1.传输优化, 降低小流串流时的内存占用和网络带宽消耗
- 2.支持tcr_session_send_mouse_scroll等鼠标事件


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.23.7-20260426-b18939d7.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.23.7-20260426-b18939d7.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.23.7-20260426-b18939d7.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.23.7-20260426-b18939d7.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.23.7-20260426-b18939d7.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.23.7-20260426-b18939d7.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.23.7-20260426-b18939d7.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.23.7-20260426-b18939d7.zip) |

---
## [1.22.13] - 2026-04-15

### Bugfix
- 修复云手机PaaS环境拉流失败问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.22.13-20260415-23f0abfa.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.22.13-20260415-23f0abfa.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.22.13-20260415-23f0abfa.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.22.13-20260415-23f0abfa.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.22.13-20260415-23f0abfa.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.22.13-20260415-23f0abfa.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.22.13-20260415-23f0abfa.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.22.13-20260415-23f0abfa.zip) |

---
## [1.22.11] - 2026-04-01

### Bugfix
- 1.解决Windows上大流拉流时其他应用的声音变小的问题
- 2.解决MacOS上fd泄露导致的崩溃问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.22.11-20260401-ecdcd08c.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.22.11-20260401-ecdcd08c.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.22.11-20260401-ecdcd08c.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.22.11-20260401-ecdcd08c.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.22.11-20260401-ecdcd08c.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.22.11-20260401-ecdcd08c.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.22.11-20260401-ecdcd08c.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.22.11-20260401-ecdcd08c.zip) |

---
## [1.22.10] - 2026-03-26

### Bugfix
- fix: 修复个别机型音频设备初始化失败问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.22.10-20260326-dfd6050d.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.22.10-20260326-dfd6050d.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.22.10-20260326-dfd6050d.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.22.10-20260326-dfd6050d.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.22.10-20260326-dfd6050d.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.22.10-20260326-dfd6050d.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.22.10-20260326-dfd6050d.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.22.10-20260326-dfd6050d.zip) |

---
## [1.22.9] - 2026-03-25

### Bugfix
- fix: 修复个别机型音频设备初始化失败问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.22.9-20260325-1a993493.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.22.9-20260325-1a993493.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.22.9-20260325-1a993493.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.22.9-20260325-1a993493.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.22.9-20260325-1a993493.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.22.9-20260325-1a993493.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.22.9-20260325-1a993493.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.22.9-20260325-1a993493.zip) |

---
## [1.22.6] - 2026-03-20

### Features
- 网络优化, 针对小流场景减少PLI请求


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.22.6-20260320-9dafd1e5.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.22.6-20260320-9dafd1e5.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.22.6-20260320-9dafd1e5.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.22.6-20260320-9dafd1e5.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.22.6-20260320-9dafd1e5.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.22.6-20260320-9dafd1e5.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.22.6-20260320-9dafd1e5.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.22.6-20260320-9dafd1e5.zip) |

---
## [1.22.5] - 2026-03-18

### Features
- 支持Linux平台

### Bugfix
- 修复一些bug


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.22.5-20260318-d23cc604.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.22.5-20260318-d23cc604.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.22.5-20260318-d23cc604.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.22.5-20260318-d23cc604.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.22.5-20260318-d23cc604.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.22.5-20260318-d23cc604.zip) |
| Linux | x86_64 | [TcrSdk-Linux-x86_64-1.22.5-20260318-d23cc604.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Linux-x86_64-1.22.5-20260318-d23cc604.zip) |

---
## [1.22.4] - 2026-03-12

### Features
- 精简日志输出


### Download

| Platform | Arch | Package |
|----------|------|---------|
| Windows | x86 & x64 | [TcrSdk-Windows-Debug-1.22.4-20260312-8453b234.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Debug-1.22.4-20260312-8453b234.zip) |
| Windows | x86 & x64 | [TcrSdk-Windows-Release-1.22.4-20260312-8453b234.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Windows-Release-1.22.4-20260312-8453b234.zip) |
| Macos | universal | [TcrSdk-Macos-universal-1.22.4-20260312-8453b234.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Macos-universal-1.22.4-20260312-8453b234.zip) |

---
## [1.22.3] - 2026-03-11

### Features
- 1.支持macos版本
- 2.新增获取可用麦克风和设置指定麦克风接口

### Bugfix
- 修复崩溃问题


### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-windows-Debug-1.22.3-20260311-a6e05db2.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.22.3-20260311-a6e05db2.zip) |
| windows | x86_64 | [TcrSdk-windows-Release-1.22.3-20260311-a6e05db2.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.22.3-20260311-a6e05db2.zip) |
| macos | universal | [TcrSdk-macos-universal-1.22.3-20260311-a6e05db2.zip](https://cg-sdk-1258344699.cos.ap-nanjing.myqcloud.com/CloudDeviceWinSDK/sdk/TcrSdk-universal-1.22.3-20260311-a6e05db2.zip) |

---

## [1.21.5] - 2026-03-03

### Bugfix
- 修复进程退出时概率性崩溃问题

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.21.5-20260303-42a1f08c1.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.21.5-20260303-42a1f08c1.zip) |
| windows | x86_64 | [TcrSdk-Release-1.21.5-20260303-42a1f08c1.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.21.5-20260303-42a1f08c1.zip) |

---

## [1.21.4] - 2026-02-26

### Bugfix
- 修复一些崩溃

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.21.4-20260226-42a1f08c1.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.21.4-20260226-42a1f08c1.zip) |
| windows | x86_64 | [TcrSdk-Release-1.21.4-20260226-42a1f08c1.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.21.4-20260226-42a1f08c1.zip) |

---

## [1.21.3] - 2026-02-04

### Features
- 新增接口`tcr_client_prepare`支持预先建立连接以优化首帧（仅CloudStream有效）

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.21.3-20260204-6229f47d3.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.21.3-20260204-6229f47d3.zip) |
| windows | x86_64 | [TcrSdk-Release-1.21.3-20260204-6229f47d3.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.21.3-20260204-6229f47d3.zip) |

---

## [1.20.0] - 2026-01-28

### Features
- 增加同时拉流路数上线到500

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.20.0-20260128-66a5031a6.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.20.0-20260128-66a5031a6.zip) |
| windows | x86_64 | [TcrSdk-Release-1.20.0-20260128-66a5031a6.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.20.0-20260128-66a5031a6.zip) |

---

## [1.19.0] - 2026-01-23

### Features
- 会话支持动态切流
- 支持回调服务端推流成功事件、实例断开事件等

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.19.0-20260123-588081334.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.19.0-20260123-588081334.zip) |
| windows | x86_64 | [TcrSdk-Release-1.19.0-20260123-588081334.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.19.0-20260123-588081334.zip) |

---

## [1.18.16] - 2026-01-21

### Bugfix
- 修复崩溃问题

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.18.16-20260121-5e63ec879.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.18.16-20260121-5e63ec879.zip) |
| windows | x86_64 | [TcrSdk-Release-1.18.16-20260121-5e63ec879.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.18.16-20260121-5e63ec879.zip) |

---

## [1.18.13] - 2025-12-29

### Features
- 优化首帧耗时&支持内部重连

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.18.13-20251229-d2ffa7acd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.18.13-20251229-d2ffa7acd.zip) |
| windows | x86_64 | [TcrSdk-Release-1.18.13-20251229-d2ffa7acd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.18.13-20251229-d2ffa7acd.zip) |

---

## [1.18.9] - 2025-12-26

### Features
- 支持首帧超时回调

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.18.9-20251226-90d39318d.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.18.9-20251226-90d39318d.zip) |
| windows | x86_64 | [TcrSdk-Release-1.18.9-20251226-90d39318d.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.18.9-20251226-90d39318d.zip) |

---

## [1.18.6] - 2025-12-25

### Features
- 精简日志打印

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.18.6-20251225-b88902529.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.18.6-20251225-b88902529.zip) |
| windows | x86_64 | [TcrSdk-Release-1.18.6-20251225-b88902529.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.18.6-20251225-b88902529.zip) |

---

## [1.18.5] - 2025-12-24

### Features
- 优化ICE配置并使用更宽松的网络切换策略

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.18.5-20251224-166f4103c.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.18.5-20251224-166f4103c.zip) |
| windows | x86_64 | [TcrSdk-Release-1.18.5-20251224-166f4103c.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.18.5-20251224-166f4103c.zip) |

---

## [1.18.4] - 2025-12-21

### Features
- 优化缓冲策略减少内存占用

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.18.4-20251221-a0858abe6.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.18.4-20251221-a0858abe6.zip) |
| windows | x86_64 | [TcrSdk-Release-1.18.4-20251221-a0858abe6.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.18.4-20251221-a0858abe6.zip) |

---

## [1.18.1] - 2025-12-19

### Features
- 支持`tcr_session_access_multi_stream`调用后默认不拉流在`tcr_session_resume_streaming`调用后开始拉流
- `tcr_session_config_default`返回的`TcrStreamProfile`支持单独设置长短边大小另一边等比缩放

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.18.1-20251219-790d9f7fa.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.18.1-20251219-790d9f7fa.zip) |
| windows | x86_64 | [TcrSdk-Release-1.18.1-20251219-790d9f7fa.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.18.1-20251219-790d9f7fa.zip) |

---

## [1.17.5] - 2025-12-11

### Features
- 回调的`TCR_SESSION_EVENT_CLIENT_STATS`数据中支持`edge_rtt`
- `TcrSessionConfig`中新增`statsInterval`参数控制TCR_SESSION_EVENT_CLIENT_STATS 触发间隔（单位秒, 范围1-60，默认1秒）

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.17.5-20251211-afa0cbab5.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.17.5-20251211-afa0cbab5.zip) |
| windows | x86_64 | [TcrSdk-Release-1.17.5-20251211-afa0cbab5.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.17.5-20251211-afa0cbab5.zip) |

---

## [1.17.4] - 2025-12-10

### Features
- 新增释放全局资源的`tcr_client_release()`接口
- 回调的`TCR_SESSION_EVENT_CLIENT_STATS`数据中支持`rtt`和`raw_rtt`

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.17.4-20251210-5ca177064.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.17.4-20251210-5ca177064.zip) |
| windows | x86_64 | [TcrSdk-Release-1.17.4-20251210-5ca177064.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.17.4-20251210-5ca177064.zip) |

---

## [1.16.7] - 2025-12-04

### Bugfix
- 修复个别机型进程退出时的崩溃问题

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.16.7-20251204-7471714df.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.16.7-20251204-7471714df.zip) |
| windows | x86_64 | [TcrSdk-Release-1.16.7-20251204-7471714df.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.16.7-20251204-7471714df.zip) |

---

## [1.17.3] - 2025-12-02

### Bugfix
- 修复底层库关闭会话时的崩溃问题

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.17.3-20251202-fa7421f20.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.17.3-20251202-fa7421f20.zip) |
| windows | x86_64 | [TcrSdk-Release-1.17.3-20251202-fa7421f20.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.17.3-20251202-fa7421f20.zip) |

---

## [1.17.2] - 2025-11-28

### Features
- 接口`tcr_session_set_remote_video_profile`支持指定实例ID
- 减少日志打印

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.17.2-20251128-84106dcfd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.17.2-20251128-84106dcfd.zip) |
| windows | x86_64 | [TcrSdk-Release-1.17.2-20251128-84106dcfd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.17.2-20251128-84106dcfd.zip) |

---

## [1.16.1] - 2025-11-26

### Bugfix
- 群控和单连没有触发`TCR_SESSION_EVENT_SCREEN_CONFIG_CHANGE`消息的问题

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.16.1-20251126-520c20b23.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.16.1-20251126-520c20b23.zip) |
| windows | x86_64 | [TcrSdk-Release-1.16.1-20251126-520c20b23.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.16.1-20251126-520c20b23.zip) |

---

## [1.16.0] - 2025-11-25

### Features
- 接口`tcr_session_resume_streaming`和`tcr_session_pause_streaming`支持传递实例ID

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.16.0-20251125-3d00776ab.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.16.0-20251125-3d00776ab.zip) |
| windows | x86_64 | [TcrSdk-Release-1.16.0-20251125-3d00776ab.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.16.0-20251125-3d00776ab.zip) |

---

## [1.15.2] - 2025-11-25

### Features
- 新增接口`tcr_session_touchscreen_touch_ex`接口

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.15.2-20251125-0df05f8ee.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.15.2-20251125-0df05f8ee.zip) |
| windows | x86_64 | [TcrSdk-Release-1.15.2-20251125-0df05f8ee.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.15.2-20251125-0df05f8ee.zip) |

---

## [1.15.0] - 2025-11-18

### Features
- 支持单会话拉最多路30路实例画面
- 新增获取观察者配置方法`tcr_video_frame_observer_default()`、`tcr_session_observer_default()`、`tcr_video_config_default()`、`tcr_data_channel_observer_default()`

### Bugfix
- 修复`tcr_instance_set_master`不生效问题

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.15.0-20251118-1830e0fb8.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.15.0-20251118-1830e0fb8.zip) |
| windows | x86_64 | [TcrSdk-Release-1.15.0-20251118-1830e0fb8.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.15.0-20251118-1830e0fb8.zip) |

---

## [1.14.1] - 2025-11-14

### Bugfix
- 删除`TcrSessionConfig`中流配置的unit规避指针传递时值无效问题

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.14.1-20251114-281f04ccd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.14.1-20251114-281f04ccd.zip) |
| windows | x86_64 | [TcrSdk-Release-1.14.1-20251114-281f04ccd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.14.1-20251114-281f04ccd.zip) |

---

## [1.14.0] - 2025-11-13

### Bugfix
- 修复`tcr_session_pause_streaming`无法停止和恢复音频问题

### Features
- 新增函数`tcr_config_default()`用于获取客户端默认配置
- `TcrSessionConfig`新增参数`enable_hardware_decode`支持输出硬解RGBA纹理

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.14.0-20251113-177ec1791.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.14.0-20251113-177ec1791.zip) |
| windows | x86_64 | [TcrSdk-Release-1.14.0-20251113-177ec1791.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.14.0-20251113-177ec1791.zip) |

---

## [1.13.2] - 2025-10-29

### Bugfix
- 修复个别工程加载程序时崩溃的问题

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.13.2-20251029-a7e7a38b1.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.13.2-20251029-a7e7a38b1.zip) |
| windows | x86_64 | [TcrSdk-Release-1.13.2-20251029-a7e7a38b1.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.13.2-20251029-a7e7a38b1.zip) |

---

## [1.13.1] - 2025-10-22

### Features
1. **视频帧回调与数据结构调整**
   - 视频帧回调由原来的**直接buffer回调**（`on_frame_buffer`）调整为基于 **handle/引用计数的 frame handle 回调**（`on_frame` & `TcrVideoFrameHandle`）。
   - 新增了与引用计数相关的接口（`add_ref`/`release`），以及新的访问接口（`get_buffer`）。
   - `TcrVideoFrameBuffer` 结构体得到了扩展，新增帧时间戳、旋转角度、实例ID/索引等字段。
2. **接口变动情况**
   - `tcr_session_create_data_channel`：新增 `type` 参数。可选为 `android` 或 `android_broadcast`，后者支持广播消息至群控会话内所有被控实例。
   - `tcr_session_enable_local_microphone`：原本的启用/禁用操作现已合并为一个 enable 布尔参数。
   - 新增 `tcr_session_get_request_id`：用于获取请求 ID。
   - 新增 `tcr_session_config_default`：返回默认会话配置，确保默认参数安全有效。
   - `TcrSessionConfig` 新增 `enable_audio` 字段，可在小流应用场景屏蔽音频模块以降低 CPU 开销。
3. **Observer 生命周期管理加强**
   - 明确要求observer结构体由业务方持有, 在`TcrSession`的整个生命周期全程保持，销毁`TcrSession`前需先置空处理。

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.13.1-20251022-ab382a72f.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.13.1-20251022-ab382a72f.zip) |
| windows | x86_64 | [TcrSdk-Release-1.13.1-20251022-ab382a72f.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.13.1-20251022-ab382a72f.zip) |

---

## [1.12.0] - 2025-09-17

### Features
- 支持新的前后端串流架构
- `tcr_client_create_session`新增一个参数`TcrSessionConfig`支持传入`user_id`

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.12.0-20250917-a558cd6ac.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.12.0-20250917-a558cd6ac.zip) |
| windows | x86_64 | [TcrSdk-Release-1.12.0-20250917-a558cd6ac.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.12.0-20250917-a558cd6ac.zip) |

---

## [1.10.8] - 2025-09-04

### Features
- 支持单独控制音频视频暂停和恢复接口
- 支持变更云端视频流分辨率
- 单连走新鉴权逻辑

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.10.8-20250904-a54add26f.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.10.8-20250904-a54add26f.zip) |
| windows | x86_64 | [TcrSdk-Release-1.10.8-20250904-a54add26f.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.10.8-20250904-a54add26f.zip) |

---

## [1.10.5] - 2025-08-29

### Features
- 支持云手机摄像头上行能力
- 支持云手机麦克风上行能力

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Release-1.10.5-20250829-2741552e0.zip](https://cg-sdk-1258344699.cos-internal.ap-nanjing.tencentcos.cn/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.10.5-20250829-2741552e0.zip) |
| windows | x86_64 | [TcrSdk-Debug-1.10.5-20250829-2741552e0.zip](https://cg-sdk-1258344699.cos-internal.ap-nanjing.tencentcos.cn/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.10.5-20250829-2741552e0.zip) |

---

## [1.8.0] - 2025-07-27

### Features
- 支持云手机串流和设备控制
- 支持批量获取云手机截图以及批量云手机控制
- 支持上传文件到云机和获取云机文件下载路径

### Download

| Platform | Arch | Package |
|----------|------|---------|
| windows | x86_64 | [TcrSdk-Debug-1.8.0-20250727-65e8d51dd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Debug-1.8.0-20250727-65e8d51dd.zip) |
| windows | x86_64 | [TcrSdk-Release-1.8.0-20250727-65e8d51dd.zip](https://tcrsdk.tencent-cloud.com/CloudDeviceWinSDK/sdk/TcrSdk-Release-1.8.0-20250727-65e8d51dd.zip) |
