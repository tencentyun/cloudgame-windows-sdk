// NOMINMAX 必须在任何会引入 windows.h 的头文件之前定义：
// windows.h 会把 min/max 定义成宏，之后所有 std::min/std::max 都会解析失败。
// app.h/ImGui 本身不引 windows.h，但下面 RENDERER_D3D11 分支的 d3d11.h/dxgi.h 会。
#if defined(_WIN32)
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#endif

#include "app.h"

#include <imgui.h>
#include <imgui_impl_sdl2.h>
#include <SDL.h>

#include "http_client.h"
#include "logger.h"
#if defined(RENDERER_D3D11)
#  include <d3d11.h>
#  include <dxgi.h>
#  include <imgui_impl_dx11.h>
#  include <SDL_syswm.h>
#else
#  include <imgui_impl_opengl3.h>
#  if defined(__APPLE__)
#    include <OpenGL/gl3.h>
#  else
#    include <GL/gl.h>
#  endif
#endif

#include <algorithm>
#include <chrono>
#include <cstring>
#if defined(__APPLE__)
#  include <sys/mount.h>
#endif
#include <nlohmann/json.hpp>
#include <sstream>
#include <thread>

#include "tcr_c_api.h"
#include "tcr_types.h"

#if defined(__APPLE__)
static std::string mac_app_bundle_path();
#endif

#if defined(_MSC_VER)
LocalBuildHooks* get_local_build_hooks_default() { return nullptr; }
#  pragma comment( \
      linker,      \
      "/alternatename:?get_local_build_hooks@@YAPAVLocalBuildHooks@@XZ=?get_local_build_hooks_default@@YAPAVLocalBuildHooks@@XZ")
#else
__attribute__((weak)) LocalBuildHooks* get_local_build_hooks() { return nullptr; }
#endif

// 当前进程常驻内存（MB）。只用于在 LoopStats 里给个量级参考；
// 精确的 GPU 显存归因要看 DXGI QueryVideoMemoryInfo / PIX，不能拿 RSS 代替。
#if defined(_WIN32)
// NOMINMAX 必须在任何 windows.h 之前：windows.h 会把 min/max 定义成宏，
// 之后所有 std::min/std::max 都会解析失败（报 illegal token on right side of '::'）。
// TcrSdkProject 顶层 CMakeLists 里加的 NOMINMAX 不会传到 Demo，这里自己兜住。
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
// windows.h 必须在 psapi.h 之前：psapi.h 用到 WINAPI/DWORD 等但没有自己包含 windows.h，
// 先包含 psapi.h 会报"missing ';' before identifier 'WINAPI'"。
// clang-format off：否则按字母序会把 psapi.h 排到 windows.h 前面，抵消这里的顺序要求。
// clang-format off
#  include <windows.h>
#  include <psapi.h>
// clang-format on
#  pragma comment(lib, "psapi.lib")
#endif
#if defined(__APPLE__)
#  include <mach/mach.h>
#endif

// =============================================================================
// Lifecycle
// =============================================================================

App::App() {}

App::~App() {
  m_is_destroying.store(true, std::memory_order_release);
  close_all_popups();
  close_session();
  if (m_tcr_client) {
    tcr_client_release(static_cast<TcrClientHandle>(m_tcr_client));
    m_tcr_client = nullptr;
  }
  for (auto& kv : m_instance_renderers) {
    kv.second->destroy();
    delete kv.second;
  }
  m_instance_renderers.clear();
  // 所有 renderer 都销毁后才能释放共享资源
  VideoRenderer::shutdown_graphics();
}

// =============================================================================
// Init
// =============================================================================

#if defined(RENDERER_D3D11)
bool App::init(SDL_Window* window, void* d3d_device, void* d3d_context) {
  m_window = window;
  m_d3d_device = d3d_device;
  m_d3d_context = d3d_context;
  // 建立渲染后端与共享 GPU 资源。此后所有 VideoRenderer 都复用它们。
  if (!VideoRenderer::init_graphics(d3d_device, d3d_context)) return false;
#else
bool App::init(SDL_Window* window, SDL_GLContext gl_context) {
  m_window = window;
  m_gl_context = gl_context;
  // OpenGL 后端不需要 device/context，共享资源建在当前 GL context 上
  if (!VideoRenderer::init_graphics(nullptr, nullptr)) return false;
#endif
  // 定位 config/ 目录：优先 SDL_GetBasePath()（可执行文件同目录；macOS 上为 .app/Contents/Resources/）
  // 下，其次回退到 macOS 的可执行文件所在目录（Contents/MacOS/）。
  {
    char* bp = SDL_GetBasePath();
    std::string base = bp ? std::string(bp) : "";
    SDL_free(bp);

    // 环境变量 TCR_CONFIG_DIR 指定的目录优先：直接改构建产物里的 config 会被下次构建的
    // copy_config_dir 覆盖，放在源码目录之外也便于多个构建共用/单独改一份配置。
    std::vector<std::string> candidates;
    if (const char* env_dir = SDL_getenv("TCR_CONFIG_DIR")) {
      if (env_dir[0]) candidates.push_back(std::string(env_dir) + "/");
    }
    candidates.push_back(base + "config/");
#if defined(__APPLE__)
    // SDL_GetBasePath() 在 macOS 上返回 Contents/Resources/，而可执行文件在 Contents/MacOS/
    size_t p = base.rfind("Resources/");
    if (p != std::string::npos) {
      candidates.push_back(base.substr(0, p) + "MacOS/config/");
    }
#endif

    m_config_dir.clear();
    for (const auto& dir : candidates) {
      m_config_names = scan_config_files(dir);
      if (!m_config_names.empty()) {
        m_config_dir = dir;
        break;
      }
    }

    // 选中优先级：TCR_CONFIG_NAME > IMGUI_DEMO_CONFIG > 第一个。
    int selected = 0;
    std::string want_name;
    if (const char* env_name = SDL_getenv("TCR_CONFIG_NAME")) want_name = env_name;
    if (want_name.empty()) want_name = Automation::initial_config_name();
    if (m_config_names.empty()) {
      LOG_WARN("App", "No json config found in config/ directory");
    } else {
      if (!want_name.empty()) {
        auto it = std::find(m_config_names.begin(), m_config_names.end(), want_name);
        if (it != m_config_names.end()) {
          selected = (int)(it - m_config_names.begin());
        } else {
          LOG_WARN("App", "'%s' not found in %s, falling back to first", want_name.c_str(), m_config_dir.c_str());
          selected = 0;
        }
      }
      select_config(selected);
    }
  }

  // 选完配置后再套用环境变量覆盖（实例列表 / 格子宽度 / autoStart / 命令文件）
  m_automation.apply_env_overrides();

  static TcrLogCallback lcb = {};
  lcb.on_log = [](void*, TcrLogLevel lv, const char* tag, const char* msg) {
    // 给 TcrSdk 日志统一加 "TcrSdk/" 前缀，与 Demo 自身日志（App/Config/Main 等）区分开。
    std::string sdk_tag = std::string("TcrSdk/") + (tag ? tag : "?");
    switch (lv) {
      case TCR_LOG_LEVEL_TRACE:
      case TCR_LOG_LEVEL_DEBUG:
        LOG_DEBUG(sdk_tag.c_str(), "%s", msg);
        break;
      case TCR_LOG_LEVEL_INFO:
        LOG_INFO(sdk_tag.c_str(), "%s", msg);
        break;
      case TCR_LOG_LEVEL_WARN:
        LOG_WARN(sdk_tag.c_str(), "%s", msg);
        break;
      case TCR_LOG_LEVEL_ERROR:
        LOG_ERROR(sdk_tag.c_str(), "%s", msg);
        break;
      default:
        break;
    }
  };
  tcr_set_log_callback(&lcb);
  tcr_set_log_level(m_sdk_log_level);
  LOG_INFO("App", "Init ok. instances=%zu concurrent=%d", m_config.get_instance_id_list().size(),
           m_config.concurrent_streaming);
  m_main_imgui_ctx = ImGui::GetCurrentContext();
  return true;
}

// =============================================================================
// Events
// =============================================================================

void App::process_event(const SDL_Event& ev) {
  for (auto* pw : m_popups) {
    if (!pw->sdl_window) continue;
    Uint32 wid = SDL_GetWindowID(pw->sdl_window);

    if (ev.type == SDL_WINDOWEVENT && ev.window.windowID == wid && ev.window.event == SDL_WINDOWEVENT_CLOSE) {
      pw->close_requested = true;
      continue;
    }

    bool match = false;
    if (ev.type == SDL_MOUSEMOTION && ev.motion.windowID == wid) match = true;
    if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.windowID == wid) match = true;
    if (ev.type == SDL_MOUSEBUTTONUP && ev.button.windowID == wid) match = true;
    if (ev.type == SDL_MOUSEWHEEL && ev.wheel.windowID == wid) match = true;
    if (ev.type == SDL_KEYDOWN && ev.key.windowID == wid) match = true;
    if (ev.type == SDL_KEYUP && ev.key.windowID == wid) match = true;
    if (ev.type == SDL_TEXTINPUT && ev.text.windowID == wid) match = true;

    if (match) {
      m_popup_events_map[wid].push_back(ev);
    }
  }
}

// =============================================================================
// Main loop
// =============================================================================

void App::update(float dt) {
  // Deferred popup close
  for (size_t i = 0; i < m_popups.size();) {
    if (m_popups[i]->close_requested) {
      destroy_popup(m_popups[i]);
      m_popups.erase(m_popups.begin() + i);
    } else {
      ++i;
    }
  }

  batch_render_frames();

  // Upload frames for all popup windows
  for (auto* pw : m_popups) {
    if (pw->renderer) {
      VideoFrame f;
      if (pw->frame_queue.pop(f)) {
        if (f.is_gpu) {
          pw->renderer->upload_gpu_frame(f.gpu);
        } else {
          pw->renderer->upload_frame(f.data_y, f.data_u, f.data_v, f.stride_y, f.stride_u, f.stride_v, f.width,
                                     f.height);
        }
      }
    }
  }

  m_automation.before_ui();

  switch (m_state) {
    case AppState::TOKEN_PAGE:
    case AppState::REQUESTING_TOKEN:
      render_token_page();
      break;
    case AppState::MULTI_STREAM:
    case AppState::DISCONNECTED:
      render_multi_stream_page(dt);
      break;
  }

  m_elapsed_seconds += dt;
  m_automation.after_ui(dt);
  m_diag.tick(dt);

  // reswitchOnce: 首屏一次性下发几百路时，服务端未必全量推流，来回切一次才会补齐。
  // 这里模拟「滚走再滚回」：切到列表尾部的同样多路，停留几秒，再切回首屏可见集合。
  if (m_config.reswitch_once && m_state == AppState::MULTI_STREAM && m_tcr_session) {
    // 集合大小取当前出流集合，而不是网格容量：实例总数可能少于网格容量。
    const size_t n = m_all_instance_ids.size();
    const size_t cur = m_current_streaming_ids.size();
    if (n > 1 && cur > 0) {
      m_reswitch_timer += dt;
      if (m_reswitch_phase == 0 && m_reswitch_timer >= (float)m_config.reswitch_delay_seconds) {
        // 切到列表里另一段连续实例。选的如果和当前集合完全重合，切流接口会认为没变化，
        // 也就起不到「滚一下」的作用，所以要保证和当前集合有交集之外的部分。
        size_t k = cur < n ? cur : n - 1;
        std::vector<std::string> other;
        other.reserve(k);
        for (size_t i = 0; i < k; ++i) other.push_back(m_all_instance_ids[n - k + i]);
        LOG_INFO("App", "reswitch: phase 0 -> 1, switching away to %zu instances", other.size());
        switch_streaming_instances(other);
        m_reswitch_phase = 1;
        m_reswitch_timer = 0;
      } else if (m_reswitch_phase == 1 && m_reswitch_timer >= (float)m_config.reswitch_hold_seconds) {
        std::vector<std::string> first;
        first.reserve(cur);
        for (size_t i = 0; i < n && first.size() < cur; ++i) first.push_back(m_all_instance_ids[i]);
        LOG_INFO("App", "reswitch: phase 1 -> 2, switching back to %zu instances", first.size());
        switch_streaming_instances(first);
        m_reswitch_phase = 2;
      }
    }
  }
}

// =============================================================================
// Popup management
// =============================================================================

#if defined(RENDERER_D3D11)
namespace {

// 给弹窗窗口建独立的 DXGI 交换链与 RTV。
// 主窗口的交换链/RTV 是 main.cpp 里的文件静态变量，弹窗拿不到，只能从同一个 device 的
// DXGI factory 新建一份（同 device 共用 DeviceContext，所以渲染时切换一下渲染目标即可）。
bool create_popup_swap_chain(ID3D11Device* device, SDL_Window* window, PopupWindow* pw) {
  if (!device) {
    LOG_ERROR("App", "Popup #%d: D3D11 device is null", pw->id);
    return false;
  }
  SDL_SysWMinfo wm_info;
  SDL_VERSION(&wm_info.version);
  if (!SDL_GetWindowWMInfo(window, &wm_info)) {
    LOG_ERROR("App", "Popup #%d: SDL_GetWindowWMInfo failed: %s", pw->id, SDL_GetError());
    return false;
  }
  HWND hwnd = wm_info.info.win.window;

  IDXGIDevice* dxgi_device = nullptr;
  IDXGIAdapter* adapter = nullptr;
  IDXGIFactory* factory = nullptr;
  HRESULT hr = device->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&dxgi_device));
  if (SUCCEEDED(hr)) hr = dxgi_device->GetParent(__uuidof(IDXGIAdapter), reinterpret_cast<void**>(&adapter));
  if (SUCCEEDED(hr)) hr = adapter->GetParent(__uuidof(IDXGIFactory), reinterpret_cast<void**>(&factory));
  auto release_dxgi = [&]() {
    if (factory) factory->Release();
    if (adapter) adapter->Release();
    if (dxgi_device) dxgi_device->Release();
  };
  if (FAILED(hr) || !factory) {
    LOG_ERROR("App", "Popup #%d: get DXGI factory failed: 0x%08lx", pw->id, (unsigned long)hr);
    release_dxgi();
    return false;
  }

  int w = 0, h = 0;
  SDL_GetWindowSize(window, &w, &h);
  if (w <= 0 || h <= 0) {
    w = 540;
    h = 960;
  }

  // 与 main.cpp 的主窗口保持同一种交换链格式（R8G8B8A8 + DISCARD blt 模型）
  DXGI_SWAP_CHAIN_DESC sd = {};
  sd.BufferCount = 2;
  sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferDesc.Width = (UINT)w;
  sd.BufferDesc.Height = (UINT)h;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow = hwnd;
  sd.SampleDesc.Count = 1;
  sd.Windowed = TRUE;
  sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

  IDXGISwapChain* swap_chain = nullptr;
  hr = factory->CreateSwapChain(device, &sd, &swap_chain);
  if (FAILED(hr) || !swap_chain) {
    LOG_ERROR("App", "Popup #%d: CreateSwapChain %dx%d failed: 0x%08lx", pw->id, w, h, (unsigned long)hr);
    release_dxgi();
    return false;
  }

  ID3D11Texture2D* back_buffer = nullptr;
  hr = swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&back_buffer));
  ID3D11RenderTargetView* rtv = nullptr;
  if (SUCCEEDED(hr) && back_buffer) hr = device->CreateRenderTargetView(back_buffer, nullptr, &rtv);
  if (back_buffer) back_buffer->Release();
  if (FAILED(hr) || !rtv) {
    LOG_ERROR("App", "Popup #%d: create RTV failed: 0x%08lx", pw->id, (unsigned long)hr);
    if (rtv) rtv->Release();
    swap_chain->Release();
    release_dxgi();
    return false;
  }
  release_dxgi();

  pw->swap_chain = swap_chain;
  pw->rtv = rtv;
  pw->swap_chain_w = w;
  pw->swap_chain_h = h;
  LOG_INFO("App", "Popup #%d: D3D11 swap chain created (%dx%d)", pw->id, w, h);
  return true;
}

// 弹窗尺寸变化时调整交换链大小（DXGI blt 模型的 back buffer 不会自己跟着窗口变）。
bool resize_popup_swap_chain(ID3D11Device* device, ID3D11DeviceContext* ctx, PopupWindow* pw, int w, int h) {
  if (!pw->swap_chain) return false;
  if (pw->swap_chain_w == w && pw->swap_chain_h == h) return pw->rtv != nullptr;

  IDXGISwapChain* swap_chain = static_cast<IDXGISwapChain*>(pw->swap_chain);
  // ResizeBuffers 要求对 back buffer 的引用已全部释放：先解绑渲染目标并 Flush。
  ctx->OMSetRenderTargets(0, nullptr, nullptr);
  if (pw->rtv) {
    static_cast<ID3D11RenderTargetView*>(pw->rtv)->Release();
    pw->rtv = nullptr;
  }
  ctx->Flush();

  HRESULT hr = swap_chain->ResizeBuffers(0, (UINT)w, (UINT)h, DXGI_FORMAT_UNKNOWN, 0);
  if (FAILED(hr)) {
    LOG_ERROR("App", "Popup #%d: ResizeBuffers %dx%d failed: 0x%08lx", pw->id, w, h, (unsigned long)hr);
    pw->swap_chain_w = w;
    pw->swap_chain_h = h;
    return false;
  }

  ID3D11Texture2D* back_buffer = nullptr;
  hr = swap_chain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&back_buffer));
  ID3D11RenderTargetView* rtv = nullptr;
  if (SUCCEEDED(hr) && back_buffer) hr = device->CreateRenderTargetView(back_buffer, nullptr, &rtv);
  if (back_buffer) back_buffer->Release();
  if (FAILED(hr) || !rtv) {
    LOG_ERROR("App", "Popup #%d: recreate RTV %dx%d failed: 0x%08lx", pw->id, w, h, (unsigned long)hr);
    if (rtv) rtv->Release();
    pw->swap_chain_w = w;
    pw->swap_chain_h = h;
    return false;
  }
  pw->rtv = rtv;
  pw->swap_chain_w = w;
  pw->swap_chain_h = h;
  return true;
}

}  // namespace
#endif  // RENDERER_D3D11

PopupWindow* App::create_popup(const std::string& title, bool is_sync, const std::string& instance_id,
                               const std::vector<std::string>& sync_ids) {
  if (!m_tcr_client) return nullptr;

  PopupWindow* pw = new PopupWindow();
  pw->id = m_next_popup_id++;
  pw->is_sync = is_sync;
  pw->instance_id = instance_id;
  pw->sync_ids = sync_ids;

  Uint32 win_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
#if !defined(RENDERER_D3D11)
  SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
  win_flags |= SDL_WINDOW_OPENGL;
#endif
  pw->sdl_window = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 540, 960, win_flags);
  if (!pw->sdl_window) {
    LOG_ERROR("App", "Popup #%d: SDL_CreateWindow failed: %s", pw->id, SDL_GetError());
    delete pw;
    return nullptr;
  }

  // ImGui context
  pw->imgui_ctx = ImGui::CreateContext();
  ImGui::SetCurrentContext(pw->imgui_ctx);
  ImGui::StyleColorsDark();
#if defined(RENDERER_D3D11)
  ImGui_ImplSDL2_InitForD3D(pw->sdl_window);
  ImGui_ImplDX11_Init(static_cast<ID3D11Device*>(m_d3d_device), static_cast<ID3D11DeviceContext*>(m_d3d_context));
  if (!create_popup_swap_chain(static_cast<ID3D11Device*>(m_d3d_device), pw->sdl_window, pw)) {
    destroy_popup(pw);
    return nullptr;
  }
#else
  ImGui_ImplSDL2_InitForOpenGL(pw->sdl_window, m_gl_context);
  ImGui_ImplOpenGL3_Init("#version 330");
#endif
  ImGui::SetCurrentContext(m_main_imgui_ctx);

  // Renderer
  pw->renderer = new VideoRenderer();
  pw->renderer->init();

  // 录制器：只有单实例大流弹窗可用（群控弹窗不录制）
  pw->recorder = new PopupRecorder();

  // Session
  TcrSessionConfig cfg = tcr_session_config_default();
  cfg.stream_profile.video_width = m_config.video_width;
  cfg.stream_profile.fps = m_config.video_fps;
  cfg.stream_profile.min_bitrate = m_config.video_min_bitrate;
  cfg.stream_profile.max_bitrate = m_config.video_max_bitrate;
  cfg.user_id = current_user_id();

  pw->session = tcr_client_create_session(static_cast<TcrClientHandle>(m_tcr_client), &cfg);
  if (!pw->session) {
    LOG_ERROR("App", "Failed to create popup session");
    destroy_popup(pw);
    return nullptr;
  }

  // Observers - user_data points to the PopupWindow itself
  TcrSessionObserver* obs = reinterpret_cast<TcrSessionObserver*>(pw->session_obs);
  memset(obs, 0, sizeof(TcrSessionObserver));
  obs->user_data = pw;
  obs->on_event = reinterpret_cast<decltype(obs->on_event)>(&App::on_popup_session_event);
  tcr_session_set_observer(static_cast<TcrSessionHandle>(pw->session), obs);

  TcrVideoFrameObserver* vobs = reinterpret_cast<TcrVideoFrameObserver*>(pw->frame_obs);
  memset(vobs, 0, sizeof(TcrVideoFrameObserver));
  vobs->user_data = pw;
  vobs->on_frame = reinterpret_cast<decltype(vobs->on_frame)>(&App::on_popup_video_frame);
  tcr_session_set_video_frame_observer(static_cast<TcrSessionHandle>(pw->session), vobs);

  // Connect
  if (is_sync) {
    std::vector<const char*> ptrs;
    for (const auto& id : sync_ids) ptrs.push_back(id.c_str());
    tcr_session_access(static_cast<TcrSessionHandle>(pw->session), ptrs.data(), static_cast<int32_t>(ptrs.size()),
                       true);
    LOG_INFO("App", "Popup #%d: sync %zu instances (group control)", pw->id, sync_ids.size());
  } else {
    const char* id_ptr = instance_id.c_str();
    tcr_session_access(static_cast<TcrSessionHandle>(pw->session), &id_ptr, 1, false);
    LOG_INFO("App", "Popup #%d: instance %s", pw->id, instance_id.c_str());
  }

  m_popups.push_back(pw);
  return pw;
}

void App::destroy_popup(PopupWindow* pw) {
  if (!pw) return;

  if (pw->imgui_ctx) {
    ImGui::SetCurrentContext(pw->imgui_ctx);
#if defined(RENDERER_D3D11)
    ImGui_ImplDX11_Shutdown();
#else
    ImGui_ImplOpenGL3_Shutdown();
#endif
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext(pw->imgui_ctx);
    pw->imgui_ctx = nullptr;
    ImGui::SetCurrentContext(m_main_imgui_ctx);
  }
#if defined(RENDERER_D3D11)
  if (pw->rtv || pw->swap_chain) {
    // 先解绑渲染目标再释放，避免设备上下文里还留着对即将销毁的 back buffer 的引用
    if (ID3D11DeviceContext* ctx = static_cast<ID3D11DeviceContext*>(m_d3d_context)) {
      ctx->OMSetRenderTargets(0, nullptr, nullptr);
    }
    if (pw->rtv) {
      static_cast<ID3D11RenderTargetView*>(pw->rtv)->Release();
      pw->rtv = nullptr;
    }
    if (pw->swap_chain) {
      static_cast<IDXGISwapChain*>(pw->swap_chain)->Release();
      pw->swap_chain = nullptr;
    }
    pw->swap_chain_w = 0;
    pw->swap_chain_h = 0;
  }
#endif
  if (pw->recorder) {
    // 弹窗关闭时如果还在录制：先摘 observer，再等编码线程收尾写完文件
    if (pw->recorder->is_recording()) {
      LOG_WARN("App", "Popup #%d closed while recording, finalize current file", pw->id);
      pw->recorder->Detach();
      pw->recorder->Stop();
      pw->record_summary = pw->recorder->summary();
      pw->record_has_error = pw->recorder->has_error();
    }
  }
  if (pw->session) {
    tcr_session_set_observer(static_cast<TcrSessionHandle>(pw->session), nullptr);
    tcr_session_set_video_frame_observer(static_cast<TcrSessionHandle>(pw->session), nullptr);
    if (m_tcr_client)
      tcr_client_destroy_session(static_cast<TcrClientHandle>(m_tcr_client),
                                 static_cast<TcrSessionHandle>(pw->session));
    pw->session = nullptr;
  }
  if (pw->recorder) {
    delete pw->recorder;
    pw->recorder = nullptr;
  }
  if (pw->renderer) {
    pw->renderer->destroy();
    delete pw->renderer;
    pw->renderer = nullptr;
  }
  if (pw->sdl_window) {
    Uint32 wid = SDL_GetWindowID(pw->sdl_window);
    m_popup_events_map.erase(wid);
    SDL_DestroyWindow(pw->sdl_window);
    pw->sdl_window = nullptr;
  }
  pw->frame_queue.clear();
  delete pw;
}

PopupWindow* App::open_instance_popup(const std::string& id) {
  std::string title = "Instance: " + (id.size() > 30 ? "..." + id.substr(id.size() - 27) : id);
  return create_popup(title, false, id, {});
}

void App::open_sync_popup(const std::set<std::string>& ids) {
  std::vector<std::string> v(ids.begin(), ids.end());
  create_popup("Sync Operations (Group Control)", true, "", v);
}

void App::close_all_popups() {
  for (auto* pw : m_popups) destroy_popup(pw);
  m_popups.clear();
  m_popup_events_map.clear();
}

// =============================================================================
// Popup callbacks - user_data is PopupWindow*
// =============================================================================

void App::on_popup_session_event(void* ud, int event, const char* data) {
  PopupWindow* pw = static_cast<PopupWindow*>(ud);
  if (!pw) return;
  TcrSessionEvent ev = (TcrSessionEvent)event;
  if (ev == TCR_SESSION_EVENT_STATE_CONNECTED) {
    pw->connected = true;
    LOG_INFO("App", "Popup #%d connected", pw->id);
  } else if (ev == TCR_SESSION_EVENT_STATE_CLOSED) {
    pw->connected = false;
    pw->close_reason = data ? data : "";
    if (pw->recorder && pw->recorder->is_recording()) {
      LOG_WARN("App", "Popup #%d closed while recording, finalize current file", pw->id);
      pw->recorder->Detach();
      pw->recorder->Stop();
      pw->record_summary = pw->recorder->summary();
      pw->record_has_error = pw->recorder->has_error();
    }
    LOG_WARN("App", "Popup #%d closed: %s", pw->id, pw->close_reason.c_str());
  } else if (ev == TCR_SESSION_EVENT_SCREEN_CONFIG_CHANGE && data) {
    // Parse rotation and screen size from event data
    try {
      auto j = nlohmann::json::parse(data);
      pw->video_width = j.value("width", 0);
      pw->video_height = j.value("height", 0);
      std::string degree = j.value("degree", "");
      // Map cloud rotation to client rotation (reverse)
      if (degree.find("90") != std::string::npos)
        pw->rotation_angle = 270;
      else if (degree.find("180") != std::string::npos)
        pw->rotation_angle = 180;
      else if (degree.find("270") != std::string::npos)
        pw->rotation_angle = 90;
      else
        pw->rotation_angle = 0;
      LOG_INFO("App", "Popup #%d screen config: %dx%d degree=%s rotation=%.0f", pw->id, pw->video_width,
               pw->video_height, degree.c_str(), pw->rotation_angle);
    } catch (...) {
    }
  }
}

void App::on_popup_video_frame(void* ud, void* fh) {
  PopupWindow* pw = static_cast<PopupWindow*>(ud);
  if (!pw || !fh) return;
  TcrVideoFrameHandle h = static_cast<TcrVideoFrameHandle>(fh);
  const TcrVideoFrameBuffer* b = tcr_video_frame_get_buffer(h);
  if (!b) return;
  pw->frame_count.fetch_add(1, std::memory_order_relaxed);
  if (pw->recorder) pw->recorder->PushVideo(*b);
  if (b->type == TCR_VIDEO_BUFFER_TYPE_GPU) {
    tcr_video_frame_add_ref(h);
    pw->frame_queue.push(VideoFrame(h, b->buffer.gpu, b->timestamp_us));
    return;
  }
  if (b->type != TCR_VIDEO_BUFFER_TYPE_I420) return;
  tcr_video_frame_add_ref(h);
  const TcrI420Buffer& i = b->buffer.i420;
  VideoFrame vf(h, i.data_y, i.data_u, i.data_v, i.stride_y, i.stride_u, i.stride_v, i.width, i.height,
                b->timestamp_us);
  pw->frame_queue.push(std::move(vf));
}

// =============================================================================
// Popup rendering
// =============================================================================

int App::toggle_popup_recording(PopupWindow* pw) {
  if (!pw || pw->is_sync || !pw->session) return -1;  // 录制只对单实例大流弹窗生效
  TcrSessionHandle s = static_cast<TcrSessionHandle>(pw->session);
  if (!pw->recorder->is_recording()) {
    if (!pw->recorder->Start()) {
      pw->record_summary = pw->recorder->summary();
      pw->record_has_error = pw->recorder->has_error();
      pw->record_popup_open = true;
      return -1;
    }
    if (!pw->recorder->Attach(s)) {
      LOG_WARN("App", "Popup #%d: remote audio frame observer rejected (audio disabled?), video-only recording",
               pw->id);
    }
    return 1;
  }
  pw->recorder->Detach();
  pw->recorder->Stop();
  pw->record_summary = pw->recorder->summary();
  pw->record_has_error = pw->recorder->has_error();
  pw->record_popup_open = true;
  return 0;
}

bool App::popup_recording_active() const {
  for (const auto* pw : m_popups) {
    if (pw->recorder && pw->recorder->is_recording()) return true;
  }
  return false;
}

void App::render_popup_windows() {
  for (auto* pw : m_popups) {
    if (pw->close_requested || !pw->sdl_window || !pw->imgui_ctx) continue;
    render_single_popup(pw);
  }
}

namespace {

size_t NextUtf8CharEnd(const std::string& s, size_t i) {
  const unsigned char c = static_cast<unsigned char>(s[i]);
  size_t len = 1;
  if ((c & 0xE0u) == 0xC0u)
    len = 2;
  else if ((c & 0xF0u) == 0xE0u)
    len = 3;
  else if ((c & 0xF8u) == 0xF0u)
    len = 4;
  if (i + len > s.size()) len = s.size() - i;
  return i + len;
}

// 按像素宽度折行：ImGui 的只读多行输入框不会自动折行，长路径需要手动插入换行符。
std::string WrapTextByPixels(const std::string& text, float max_width) {
  if (max_width <= 1.0f) return text;
  std::string out;
  size_t pos = 0;
  while (pos <= text.size()) {
    const size_t nl = text.find('\n', pos);
    const std::string line = text.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos);
    if (!line.empty() && ImGui::CalcTextSize(line.c_str()).x > max_width) {
      std::string cur;
      for (size_t i = 0; i < line.size();) {
        const size_t next = NextUtf8CharEnd(line, i);
        const std::string ch = line.substr(i, next - i);
        if (!cur.empty() && ImGui::CalcTextSize((cur + ch).c_str()).x > max_width) {
          out += cur;
          out += '\n';
          cur.clear();
        }
        cur += ch;
        i = next;
      }
      out += cur;
    } else {
      out += line;
    }
    if (nl == std::string::npos) break;
    out += '\n';
    pos = nl + 1;
  }
  return out;
}

int CountLines(const std::string& text) {
  int n = 1;
  for (char c : text) {
    if (c == '\n') ++n;
  }
  return n;
}

}  // namespace

void App::render_single_popup(PopupWindow* pw) {
  ImGui::SetCurrentContext(pw->imgui_ctx);

  int win_w = 0, win_h = 0;
  SDL_GetWindowSize(pw->sdl_window, &win_w, &win_h);

#if defined(RENDERER_D3D11)
  if (win_w <= 0 || win_h <= 0) {
    // 窗口最小化：ImGui 的 DisplaySize 为 0，跳过这一帧绘制
    ImGui::SetCurrentContext(m_main_imgui_ctx);
    return;
  }
  ID3D11Device* device = static_cast<ID3D11Device*>(m_d3d_device);
  ID3D11DeviceContext* ctx = static_cast<ID3D11DeviceContext*>(m_d3d_context);
  resize_popup_swap_chain(device, ctx, pw, win_w, win_h);
  if (!pw->rtv) {
    ImGui::SetCurrentContext(m_main_imgui_ctx);
    return;
  }
  ID3D11RenderTargetView* rtv = static_cast<ID3D11RenderTargetView*>(pw->rtv);
  ctx->OMSetRenderTargets(1, &rtv, nullptr);
  const float clear_color[4] = {0.08f, 0.08f, 0.08f, 1.0f};
  ctx->ClearRenderTargetView(rtv, clear_color);
#else
  SDL_GL_MakeCurrent(pw->sdl_window, m_gl_context);

  int draw_w, draw_h;
  SDL_GL_GetDrawableSize(pw->sdl_window, &draw_w, &draw_h);

  glViewport(0, 0, draw_w, draw_h);
  glClearColor(0.08f, 0.08f, 0.08f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
#endif

  // Replay buffered events
  Uint32 wid = SDL_GetWindowID(pw->sdl_window);
  auto it = m_popup_events_map.find(wid);
  if (it != m_popup_events_map.end()) {
    for (const auto& ev : it->second) ImGui_ImplSDL2_ProcessEvent(&ev);
    it->second.clear();
  }

#if defined(RENDERER_D3D11)
  ImGui_ImplDX11_NewFrame();
#else
  ImGui_ImplOpenGL3_NewFrame();
#endif
  ImGui_ImplSDL2_NewFrame();
  ImGui::NewFrame();

  int w = win_w, h = win_h;
  ImGui::SetNextWindowPos(ImVec2(0, 0));
  ImGui::SetNextWindowSize(ImVec2((float)w, (float)h));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

  char win_id[32];
  snprintf(win_id, sizeof(win_id), "##popup_%d", pw->id);
  ImGui::Begin(win_id, nullptr,
               ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBringToFrontOnFocus);

  // Top bar
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 4));
  bool close_clicked = ImGui::Button("Close");
  ImGui::SameLine();

  // Info
  TcrSessionHandle popup_session = static_cast<TcrSessionHandle>(pw->session);
  if (pw->is_sync) {
    ImGui::Text("Sync: %zu instances", pw->sync_ids.size());
  } else {
    std::string sid =
        pw->instance_id.size() > 30 ? "..." + pw->instance_id.substr(pw->instance_id.size() - 27) : pw->instance_id;
    ImGui::Text("Instance: %s", sid.c_str());
  }
  ImGui::SameLine();
  const bool closed = !pw->close_reason.empty();
  ImGui::TextColored(
      pw->connected ? ImVec4(0.3f, 1, 0.3f, 1) : (closed ? ImVec4(1, 0.3f, 0.3f, 1) : ImVec4(1, 1, 0.3f, 1)),
      pw->connected ? "Connected" : (closed ? "Closed" : "Connecting..."));

  ImGui::SameLine(0, 20);
  auto sendKey = [&](const char* label, int code) {
    if (ImGui::Button(label) && popup_session) {
      tcr_session_send_keyboard_event(popup_session, code, true);
      tcr_session_send_keyboard_event(popup_session, code, false);
    }
  };
  sendKey("Back", 158);
  ImGui::SameLine();
  sendKey("Home", 172);
  ImGui::SameLine();
  sendKey("Menu", 139);
  ImGui::SameLine();
  if (!pw->is_sync && pw->recorder) {
    const bool rec = pw->recorder->is_recording();
    if (rec) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f, 0.15f, 0.15f, 1.0f));
    if (ImGui::Button(rec ? "Stop" : "Record")) toggle_popup_recording(pw);
    if (rec) ImGui::PopStyleColor();
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip(rec ? "Stop recording and save MP4" : "Record video + audio into an MP4 file");
  }
  ImGui::PopStyleVar();

  float bar_h = ImGui::GetCursorPosY();
  ImVec2 avail((float)w, (float)h - bar_h);

  if (pw->renderer && pw->renderer->has_frame()) {
    float tex_w = (float)pw->renderer->frame_width();
    float tex_h = (float)pw->renderer->frame_height();
    float rot = pw->rotation_angle;
    int vid_w = pw->video_width;
    int vid_h = pw->video_height;

    // If no screen config received yet, use texture size as video size
    if (vid_w <= 0 || vid_h <= 0) {
      vid_w = (int)tex_w;
      vid_h = (int)tex_h;
    }

    // Calculate display size considering rotation
    // For 90/270 rotation, the displayed aspect ratio is swapped (height/width)
    float display_w, display_h;
    bool is_rotated = (rot == 90 || rot == 270);
    if (is_rotated) {
      display_w = (float)vid_h;  // swapped
      display_h = (float)vid_w;
    } else {
      display_w = (float)vid_w;
      display_h = (float)vid_h;
    }

    // Fit to available area while maintaining aspect ratio
    float scale = std::min(avail.x / display_w, avail.y / display_h);
    ImVec2 isz(display_w * scale, display_h * scale);

    // Center in available area
    float px = (avail.x - isz.x) * 0.5f;
    float py = (avail.y - isz.y) * 0.5f;
    ImGui::SetCursorPos(ImVec2(px, bar_h + py));
    ImVec2 ip = ImGui::GetCursorScreenPos();

    // Render video (texture is always unrotated I420, rotation is display-only)
    // For now, render the texture as-is with aspect ratio correction
    // The GPU texture contains the raw frame; rotation would need shader support
    // So we render fitting the rotated aspect ratio
    ImGui::Image((ImTextureID)(intptr_t)pw->renderer->get_texture_id(), isz, ImVec2(0, 1), ImVec2(1, 0));

    // Touch input: transform view coordinates to cloud screen coordinates
    if (ImGui::IsItemHovered() && popup_session) {
      ImVec2 mouse = ImGui::GetMousePos();
      // Normalized coordinates in the view [0, 1]
      float nx = (mouse.x - ip.x) / isz.x;
      float ny = (mouse.y - ip.y) / isz.y;
      nx = std::max(0.0f, std::min(1.0f, nx));
      ny = std::max(0.0f, std::min(1.0f, ny));

      // Transform based on rotation (view coords -> cloud screen coords)
      // Cloud screen is always vid_w x vid_h (physical, unrotated)
      int cx, cy;
      if (rot == 90) {
        // Client rotated 90 CW to compensate cloud 270
        cx = (int)(ny * vid_w);
        cy = (int)((1.0f - nx) * vid_h);
      } else if (rot == 180) {
        cx = (int)((1.0f - nx) * vid_w);
        cy = (int)((1.0f - ny) * vid_h);
      } else if (rot == 270) {
        // Client rotated 270 CW to compensate cloud 90
        cx = (int)((1.0f - ny) * vid_w);
        cy = (int)(nx * vid_h);
      } else {
        cx = (int)(nx * vid_w);
        cy = (int)(ny * vid_h);
      }

      // event_touch 的 timestamp 用 Unix epoch 毫秒（与 QtQuick Demo 的 Date.now() 一致），
      // 不用 SDL_GetTicks()——后者是程序启动以来的单调毫秒，不是 epoch。
      auto now_ms = []() {
        return std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::system_clock::now().time_since_epoch())
            .count();
      };
      if (ImGui::IsMouseClicked(0)) tcr_session_touchscreen_touch(popup_session, cx, cy, 0, vid_w, vid_h, now_ms());
      if (ImGui::IsMouseDown(0) && ImGui::IsMouseDragging(0))
        tcr_session_touchscreen_touch(popup_session, cx, cy, 1, vid_w, vid_h, now_ms());
      if (ImGui::IsMouseReleased(0)) tcr_session_touchscreen_touch(popup_session, cx, cy, 2, vid_w, vid_h, now_ms());
      float wheel = ImGui::GetIO().MouseWheel;
      if (wheel != 0.0f) tcr_session_send_mouse_scroll(popup_session, wheel > 0 ? 1.0f : -1.0f);
    }
  } else if (!pw->close_reason.empty()) {
    // 会话已被关闭（拉流/连接失败等）：显式展示 SDK 带回的关闭原因，避免只显示 "Waiting for video"
    ImGui::SetCursorPos(ImVec2(avail.x * 0.1f, bar_h + avail.y * 0.4f));
    ImGui::PushTextWrapPos(avail.x * 0.9f);
    ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "Session closed: %s", pw->close_reason.c_str());
    ImGui::TextWrapped("Instance: %s", pw->instance_id.c_str());
    ImGui::PopTextWrapPos();
  } else {
    ImGui::SetCursorPos(ImVec2(avail.x * 0.3f, bar_h + avail.y * 0.45f));
    ImGui::Text("Waiting for video...");
  }

  // 录制完成提示：显示保存路径与结果，点 OK 关闭后按钮恢复为 Record
  if (pw->record_popup_open && !pw->record_summary.empty()) ImGui::OpenPopup("Recording finished");
  if (ImGui::BeginPopupModal("Recording finished", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    const ImGuiStyle& style = ImGui::GetStyle();
    const float wrap_w = std::max(240.0f, std::min(720.0f, ImGui::GetIO().DisplaySize.x - 64.0f));
    const float text_w = std::max(80.0f, wrap_w - style.FramePadding.x * 2.0f - 4.0f);
    // 用只读多行输入框显示结果：文本可选中复制；ImGui 的多行输入框不会自动折行，
    // 长的保存路径先按像素宽度手动折行，避免弹窗被撑宽或内容被截断。
    const std::string wrapped_summary = WrapTextByPixels(pw->record_summary, text_w);
    std::vector<char> summary_buf(wrapped_summary.begin(), wrapped_summary.end());
    summary_buf.push_back('\0');
    const float summary_h =
        CountLines(wrapped_summary) * ImGui::GetTextLineHeight() + style.FramePadding.y * 2.0f + 6.0f;
    ImGui::InputTextMultiline("##record_summary", summary_buf.data(), summary_buf.size(), ImVec2(wrap_w, summary_h),
                              ImGuiInputTextFlags_ReadOnly);
#if defined(__APPLE__)
    if (pw->record_has_error) {
      const std::string bundle = mac_app_bundle_path();
      if (!bundle.empty()) {
        const std::string cmd = "xattr -cr \"" + bundle + "\"";
        ImGui::Spacing();
        ImGui::PushTextWrapPos(ImGui::GetCursorPos().x + wrap_w);
        ImGui::TextWrapped(
            "macOS: if recording failed because the app is quarantined, quit the app, run this command, then try "
            "again:");
        ImGui::PopTextWrapPos();
        const std::string wrapped_cmd = WrapTextByPixels(cmd, text_w);
        std::vector<char> cmd_buf(wrapped_cmd.begin(), wrapped_cmd.end());
        cmd_buf.push_back('\0');
        const float cmd_h = CountLines(wrapped_cmd) * ImGui::GetTextLineHeight() + style.FramePadding.y * 2.0f + 6.0f;
        ImGui::InputTextMultiline("##xattr_command", cmd_buf.data(), cmd_buf.size(), ImVec2(wrap_w, cmd_h),
                                  ImGuiInputTextFlags_ReadOnly);
        if (ImGui::Button("Copy command")) ImGui::SetClipboardText(cmd.c_str());
        ImGui::SameLine();
        ImGui::TextUnformatted("(or select the command above and copy)");
      }
    }
#endif
    ImGui::Separator();
    if (ImGui::Button("OK", ImVec2(120, 0)) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
      pw->record_popup_open = false;
      pw->record_summary.clear();
      pw->record_has_error = false;
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Copy result")) ImGui::SetClipboardText(pw->record_summary.c_str());
    ImGui::EndPopup();
  }

  ImGui::End();
  ImGui::PopStyleVar();
  ImGui::Render();
#if defined(RENDERER_D3D11)
  ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
  static_cast<IDXGISwapChain*>(pw->swap_chain)->Present(1, 0);
#else
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
  SDL_GL_SwapWindow(pw->sdl_window);
#endif

  ImGui::SetCurrentContext(m_main_imgui_ctx);
#if !defined(RENDERER_D3D11)
  SDL_GL_MakeCurrent(m_window, m_gl_context);
#endif

  if (close_clicked) pw->close_requested = true;
}

// =============================================================================
// Config selection
// =============================================================================

void App::select_config(int index) {
  if (index < 0 || index >= (int)m_config_names.size()) return;
  std::string path = m_config_dir + m_config_names[index] + ".json";
  if (m_config.load(path)) {
    m_selected_config = index;
    // 用配置中的 instanceIds 刷新可编辑输入框
    std::memset(m_instance_ids_buf, 0, sizeof(m_instance_ids_buf));
    std::strncpy(m_instance_ids_buf, m_config.instance_ids.c_str(), sizeof(m_instance_ids_buf) - 1);
    // 用配置中的 gridCellWidth 刷新可编辑输入框
    std::memset(m_grid_cell_width_buf, 0, sizeof(m_grid_cell_width_buf));
    snprintf(m_grid_cell_width_buf, sizeof(m_grid_cell_width_buf), "%d", m_config.grid_cell_width);
    LOG_INFO("App", "Selected config [%d] %s (instances=%zu)", index, m_config_names[index].c_str(),
             m_config.get_instance_id_list().size());
    // 配置里声明的 configName 是给「共享一份配置、按环境变量选文件」的场景标记自己身份的，
    // 这里不信任目录里恰好同名的其它文件，只用来发现放错位置。
    if (const char* env_name = SDL_getenv("TCR_CONFIG_NAME")) {
      if (m_config.config_name != env_name) {
        LOG_WARN("App", "%s declares configName='%s' but TCR_CONFIG_NAME='%s'", path.c_str(),
                 m_config.config_name.c_str(), env_name);
      }
    }
  } else {
    LOG_WARN("App", "Failed to load config %s", path.c_str());
  }
}

// =============================================================================
// Token
// =============================================================================

const char* App::current_user_id() const {
  // 输入框为空时返回 NULL：SDK 对空 user_id 不写进建连请求，交由服务端按默认处理。
  return m_user_id_buf[0] ? m_user_id_buf : nullptr;
}

void App::request_token() {
  if (m_state == AppState::REQUESTING_TOKEN) return;
  m_state = AppState::REQUESTING_TOKEN;
  m_error_message.clear();
  // 将输入框中的 instanceIds 同步回配置（用户可能已修改）
  m_config.instance_ids = m_instance_ids_buf;
  // 将输入框中的 gridCellWidth 同步回配置（用户可能已覆盖 json 默认值）
  int cell_width = std::atoi(m_grid_cell_width_buf);
  if (cell_width > 0) m_config.grid_cell_width = cell_width;
  auto ids = m_config.get_instance_id_list();
  if (ids.empty()) {
    m_error_message = "No instance IDs";
    m_state = AppState::TOKEN_PAGE;
    return;
  }
  nlohmann::json req;
  req["RequestId"] = "imgui-" + std::to_string(SDL_GetTicks());
  nlohmann::json arr = nlohmann::json::array();
  for (const auto& id : ids) arr.push_back(id);
  req["AndroidInstanceIds"] = arr;
  if (m_config.app_id != 0) req["AppId"] = m_config.app_id;
  std::string url = m_config.base_url + m_config.api_path;
  std::string body = req.dump();
  std::thread([this, url, body]() {
    HttpResponse r = http_post(url, body);
    if (!r.ok()) {
      m_error_message = "HTTP " + std::to_string(r.status_code);
      m_state = AppState::TOKEN_PAGE;
      return;
    }
    try {
      auto j = nlohmann::json::parse(r.body);
      if (j.contains("Error")) {
        m_error_message = j["Error"].value("Code", "") + ": " + j["Error"].value("Message", "");
        m_state = AppState::TOKEN_PAGE;
        return;
      }
      m_token = j.value("Token", "");
      m_access_info = j.value("AccessInfo", "");
      if (m_token.empty() || m_access_info.empty()) {
        m_error_message = "Missing Token/AccessInfo";
        m_state = AppState::TOKEN_PAGE;
        return;
      }
      start_multi_streaming();
    } catch (const std::exception& e) {
      m_error_message = e.what();
      m_state = AppState::TOKEN_PAGE;
    }
  }).detach();
}

// =============================================================================
// Multi-stream
// =============================================================================

void App::start_multi_streaming() {
  m_error_message.clear();
  m_tcr_client = tcr_client_get_instance();
  if (!m_tcr_client) {
    m_error_message = "No TcrClient";
    m_state = AppState::TOKEN_PAGE;
    return;
  }

  TcrConfig cfg = tcr_config_default();
  cfg.token = m_token.c_str();
  cfg.accessInfo = m_access_info.c_str();
  cfg.hardwareDecode = m_config.hardware_decode;
  LOG_INFO("App", "tcr_client_init hardwareDecode=%d", cfg.hardwareDecode ? 1 : 0);
  if (tcr_client_init(static_cast<TcrClientHandle>(m_tcr_client), &cfg) != TCR_SUCCESS) {
    m_error_message = "tcr_client_init failed";
    m_state = AppState::TOKEN_PAGE;
    return;
  }

  if (LocalBuildHooks* hooks = get_local_build_hooks()) {
    hooks->before_access(m_tcr_client);
  }

  m_tcr_instance = tcr_client_get_android_instance(static_cast<TcrClientHandle>(m_tcr_client));
  m_all_instance_ids = m_config.get_instance_id_list();
  m_instance_states.clear();
  m_current_streaming_ids.clear();
  m_checked_instances.clear();
  for (const auto& id : m_all_instance_ids) m_instance_states[id] = InstanceState::Connecting;

  // 在创建 session 前，先按当前窗口尺寸算好动态并发上限（= 窗口可平铺的子流画面数量）。
  // grid 可用区域与 render_multi_stream_page 保持一致：顶栏 44，底栏 28。
  {
    int win_w = 0, win_h = 0;
    SDL_GetWindowSize(m_window, &win_w, &win_h);
    float aw = (float)win_w;
    float ah = (float)win_h - 44.0f - 28.0f;
    recompute_concurrent_streaming(aw, ah);
  }

  create_multi_session();
  access_all_instances();
  m_state = AppState::MULTI_STREAM;
}

void App::create_multi_session() {
  close_session();

  TcrSessionConfig c = tcr_session_config_default();
  c.user_id = current_user_id();
  c.stream_profile.video_width = m_config.video_width;
  c.stream_profile.fps = m_config.video_fps;
  c.stream_profile.min_bitrate = m_config.video_min_bitrate;
  c.stream_profile.max_bitrate = m_config.video_max_bitrate;
  // 并发数由窗口尺寸动态计算（recompute_concurrent_streaming 已在上游调用时算出）。
  // 保证 concurrentStreamingInstances 始终等于当前窗口可渲染的子流画面数量。
  c.concurrentStreamingInstances = m_computed_concurrent > 0 ? m_computed_concurrent : m_config.concurrent_streaming;
  c.shared_decoder_count = m_config.shared_decoder_count;
  m_session_concurrent_limit = c.concurrentStreamingInstances;

  m_tcr_session = tcr_client_create_session(static_cast<TcrClientHandle>(m_tcr_client), &c);
  if (!m_tcr_session) {
    m_error_message = "create_session failed";
    m_state = AppState::TOKEN_PAGE;
    return;
  }

  TcrSessionObserver* o = reinterpret_cast<TcrSessionObserver*>(m_session_observer_storage);
  memset(o, 0, sizeof(TcrSessionObserver));
  o->user_data = this;
  o->on_event = reinterpret_cast<decltype(o->on_event)>(&App::on_multi_session_event);
  tcr_session_set_observer(static_cast<TcrSessionHandle>(m_tcr_session), o);

  TcrVideoFrameObserver* v = reinterpret_cast<TcrVideoFrameObserver*>(m_video_frame_observer_storage);
  memset(v, 0, sizeof(TcrVideoFrameObserver));
  v->user_data = this;
  v->on_frame = reinterpret_cast<decltype(v->on_frame)>(&App::on_multi_video_frame);
  tcr_session_set_video_frame_observer(static_cast<TcrSessionHandle>(m_tcr_session), v);
}

void App::access_all_instances() {
  if (!m_tcr_session || m_all_instance_ids.empty()) return;
  std::vector<const char*> p;
  for (const auto& id : m_all_instance_ids) p.push_back(id.c_str());

  // 首屏要出流的实例随接入请求一起下发，不再等连上后补一次 switch：
  // 刚 connected 时 uploader 未必已连上 edge，那一跳的 switch 可能被 edge 丢掉。
  // 滚动位置为 0 时的可见区就是列表前 concurrentStreamingInstances 个，无需再算几何。
  const int lim = m_computed_concurrent > 0 ? m_computed_concurrent : m_config.concurrent_streaming;
  std::vector<const char*> dp;
  m_current_streaming_ids.clear();
  for (size_t i = 0; i < m_all_instance_ids.size() && (int)i < lim; ++i) {
    dp.push_back(m_all_instance_ids[i].c_str());
    m_current_streaming_ids.insert(m_all_instance_ids[i]);
  }

  LOG_INFO("App", "access_multi_stream_ex: instances=%zu, default_streaming=%zu", p.size(), dp.size());
  tcr_session_access_multi_stream_ex(static_cast<TcrSessionHandle>(m_tcr_session), p.data(), (int32_t)p.size(),
                                     dp.data(), (int32_t)dp.size());
}

void App::close_session() {
  if (m_tcr_session) {
    tcr_session_set_observer(static_cast<TcrSessionHandle>(m_tcr_session), nullptr);
    tcr_session_set_video_frame_observer(static_cast<TcrSessionHandle>(m_tcr_session), nullptr);
    if (m_tcr_client)
      tcr_client_destroy_session(static_cast<TcrClientHandle>(m_tcr_client),
                                 static_cast<TcrSessionHandle>(m_tcr_session));
    m_tcr_session = nullptr;
  }
  m_multi_frame_cache.clear();
  m_current_streaming_ids.clear();
}

// =============================================================================
// Multi-stream callbacks
// =============================================================================

void App::on_multi_session_event(void* ud, int ev, const char* d) {
  App* s = static_cast<App*>(ud);
  if (!s || s->m_is_destroying.load(std::memory_order_acquire)) return;
  if ((TcrSessionEvent)ev == TCR_SESSION_EVENT_STATE_CONNECTED) {
    // 会话连上不代表所有实例都出流。这里只把「还未出流」的实例置为 Connecting，
    // 真正的 On 由视频帧回调和切换完成事件里的 actual 驱动。
    for (auto& kv : s->m_instance_states) {
      if (kv.second != InstanceState::Connected) kv.second = InstanceState::Connecting;
    }
  } else if ((TcrSessionEvent)ev == TCR_SESSION_EVENT_STATE_CLOSED) {
    for (auto& kv : s->m_instance_states) kv.second = InstanceState::Offline;
    {
      std::lock_guard<std::mutex> lock(s->m_instance_offline_mutex);
      s->m_instance_fail_reason.clear();
    }
    s->m_state = AppState::DISCONNECTED;
    s->m_error_message = d ? d : "closed";
  } else if ((TcrSessionEvent)ev == TCR_SESSION_EVENT_CLIENT_STATS && d) {
    s->m_client_stats = d;
  } else if ((TcrSessionEvent)ev == TCR_SESSION_EVENT_STREAMING_SWITCH_COMPLETED && d) {
    // 每次 switch 恰好一次回执。status 只描述「云端往返是否完成」：
    //   success = 已答复，failed 里是服务端给出的实例级结果
    //   timeout / fail = 没完成往返，其余字段为空，状态保持原样（原因看日志）
    try {
      auto j = nlohmann::json::parse(d);
      const std::string status = j.value("status", "");
      LOG_INFO("App", "switch completed: %s", d);
      if (status != "success") {
        return;
      }

      std::lock_guard<std::mutex> lock(s->m_instance_offline_mutex);
      // 记录服务端给出的失败原因原文，渲染时直接展示，不做映射。
      if (j.contains("failed") && j["failed"].is_array()) {
        for (const auto& item : j["failed"]) {
          if (!item.contains("instance_id")) continue;
          s->m_instance_fail_reason[item["instance_id"].get<std::string>()] = item.value("reason", "");
        }
      }
      // 本次切换成功的实例说明已正常，清掉失败原因（切回来就恢复显示）
      if (j.contains("succeeded") && j["succeeded"].is_array()) {
        for (const auto& item : j["succeeded"]) {
          s->m_instance_fail_reason.erase(item.get<std::string>());
        }
      }
      // 2. actual 是 SDK 认为在出流的实例集合。不在其中的说明当前没有出流意图，
      //    清掉其 offline 标记即可（offline 标记只描述服务端答复，不代表出流意图）。
      //    文本状态的 On/Off 由渲染时依据是否有帧推导，这里不改。
    } catch (...) {
    }
  }
}

void App::on_multi_video_frame(void* ud, void* fh) {
  App* s = static_cast<App*>(ud);
  if (!s || !fh || s->m_is_destroying.load(std::memory_order_acquire)) return;
  TcrVideoFrameHandle h = static_cast<TcrVideoFrameHandle>(fh);
  const TcrVideoFrameBuffer* b = tcr_video_frame_get_buffer(h);
  if (!b) return;

  std::string id;
  if (b->instance_id) id = b->instance_id;
  if (id.empty()) return;

  // per-instance 帧统计：记录本 2s 统计段内每路收到的帧数（性能测试主指标）。
  // 此回调在 SDK 解码线程执行，须加锁保护跨线程读写。
  {
    std::lock_guard<std::mutex> lock(s->m_frame_stat_mutex);
    s->m_frame_count_window[id]++;
    s->m_frame_count_total[id]++;
  }

  // 该实例已有帧到达，说明它当前是在出流的，清掉 offline 标记。
  // 注意：帧回调只负责「清标记」，文本状态由渲染时依据 m_frame_count_total 推导，
  // 避免在解码线程频繁改写状态导致 UI 抖动。画面渲染不依赖这里。
  {
    std::lock_guard<std::mutex> lock(s->m_instance_offline_mutex);
    s->m_instance_fail_reason.erase(id);
  }

  if (b->type == TCR_VIDEO_BUFFER_TYPE_GPU) {
    // 硬件解码：GPU 纹理，零拷贝交给渲染线程
    s->m_diag.on_decoded_frame(true);
    tcr_video_frame_add_ref(h);
    s->m_multi_frame_cache.push(id, VideoFrame(h, b->buffer.gpu, b->timestamp_us));
    return;
  }

  if (b->type != TCR_VIDEO_BUFFER_TYPE_I420) return;
  s->m_diag.on_decoded_frame(false);
  tcr_video_frame_add_ref(h);
  const TcrI420Buffer& i = b->buffer.i420;
  s->m_multi_frame_cache.push(id, VideoFrame(h, i.data_y, i.data_u, i.data_v, i.stride_y, i.stride_u, i.stride_v,
                                             i.width, i.height, b->timestamp_us));
}

// =============================================================================
// Batch render & stream switching
// =============================================================================

void App::batch_render_frames() {
  auto frames = m_multi_frame_cache.swap_all();
  // 上传耗时单独计时：它发生在 update() 内部，不扣掉会被算进 ui 段
  const Uint64 up_start = SDL_GetPerformanceCounter();
  for (auto& kv : frames) {
    if (!kv.second.valid()) continue;
    VideoRenderer* r = get_or_create_renderer(kv.first);
    if (!r) continue;
    if (kv.second.is_gpu) {
      // 硬解路径：失败时不回退（GPU 帧没有 I420 数据可用），仅告警一次
      if (!r->upload_gpu_frame(kv.second.gpu)) {
        static bool warned = false;
        if (!warned) {
          warned = true;
          LOG_WARN("App", "upload_gpu_frame failed (platform=%d format=%d), frames will not render",
                   (int)kv.second.gpu.platform, (int)kv.second.gpu.pixel_format);
        }
      }
    } else {
      r->upload_frame(kv.second.data_y, kv.second.data_u, kv.second.data_v, kv.second.stride_y, kv.second.stride_u,
                      kv.second.stride_v, kv.second.width, kv.second.height);
    }
  }
  if (!frames.empty()) {
    m_diag.on_frames_uploaded(
        (double)(SDL_GetPerformanceCounter() - up_start) * 1000.0 / (double)SDL_GetPerformanceFrequency(),
        frames.size());
  }
}

VideoRenderer* App::get_or_create_renderer(const std::string& id) {
  auto it = m_instance_renderers.find(id);
  if (it != m_instance_renderers.end()) return it->second;
  VideoRenderer* r = new VideoRenderer();
  if (!r->init()) {
    delete r;
    return nullptr;
  }
  m_instance_renderers[id] = r;
  return r;
}

std::vector<std::string> App::calculate_visible_instances(float sy, float vh, float ch) {
  if (ch <= 0 || m_all_instance_ids.empty()) return {};
  int c = m_grid.cols;
  int sr = std::max(0, (int)(sy / ch));
  int er = (int)((sy + vh) / ch) + 1;
  int si = std::max(0, sr * c);
  int ei = std::min(er * c, (int)m_all_instance_ids.size());
  std::vector<std::string> v;
  for (int i = si; i < ei; ++i) v.push_back(m_all_instance_ids[i]);
  return v;
}

void App::switch_streaming_instances(const std::vector<std::string>& ids) {
  if (!m_tcr_session || ids.empty()) return;
  // 并发上限由窗口尺寸动态计算得到；若尚未计算（理论上不会），回退到 config 默认值。
  int lim = m_computed_concurrent > 0 ? m_computed_concurrent : m_config.concurrent_streaming;
  std::vector<const char*> p;
  for (size_t i = 0; i < ids.size() && (int)i < lim; ++i) p.push_back(ids[i].c_str());
  tcr_session_switch_streaming_instances(static_cast<TcrSessionHandle>(m_tcr_session), p.data(), (int32_t)p.size());
  m_current_streaming_ids.clear();
  for (const auto& id : p) m_current_streaming_ids.insert(id);
}

void App::recompute_concurrent_streaming(float avail_w, float avail_h) {
  // 格子尺寸固定：单个子流画面的宽度由 config.grid_cell_width 决定，
  // 视频区 16:9，含左右内边距 12、底部状态条（显示实例 ID 时 30，否则 18）、格子间距 6
  // （常量与 render_multi_stream_page 保持一致）。
  const float cell_vw = (float)m_config.grid_cell_width;
  const float cell_vh = cell_vw * 16.0f / 9.0f;
  const float cw = cell_vw + 12.0f;
  const float ch = cell_vh + (m_config.show_instance_id ? 30.0f : 18.0f);
  const float sp = 6.0f;

  int cols = std::max(1, (int)((avail_w + sp) / (cw + sp)));
  int rows = std::max(1, (int)((avail_h + sp) / (ch + sp)));
  int n = cols * rows;

  // 每格在屏幕上的实际像素就是画质上限：按 2x（给 Retina / 放大留余量）限制每路
  // RGBA 纹理尺寸。数百路平铺时这是显存占用的决定性因素——不限制的话每路都会按
  // 解码分辨率留一张全尺寸 RGBA，500 路就是几百 MB 的纯浪费。
  VideoRenderer::set_max_output_size((int)(cell_vw * 2), (int)(cell_vh * 2));

  m_grid.cols = cols;
  m_computed_concurrent = n;
  m_last_grid_display_w = avail_w;
  m_last_grid_display_h = avail_h;

  LOG_INFO("App",
           "recompute_concurrent_streaming: display=%.0fx%.0f avail=%.0fx%.0f cell=%.0fx%.0f cols=%d rows=%d "
           "concurrent=%d",
           ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y, avail_w, avail_h, cell_vw, cell_vh, cols, rows,
           n);
}

void App::rebuild_session_with_new_limit() {
  if (!m_tcr_client || m_all_instance_ids.empty()) return;
  LOG_INFO("App", "rebuild_session_with_new_limit: concurrent %d -> %d", m_session_concurrent_limit,
           m_computed_concurrent);
  create_multi_session();  // 内部会 close_session 并用新的 m_computed_concurrent 重建
  access_all_instances();  // 新并发上限下的首屏出流实例随接入请求下发
}

// =============================================================================
// Log level
// =============================================================================

namespace {
const TcrLogLevel kSdkLogLevels[] = {TCR_LOG_LEVEL_TRACE, TCR_LOG_LEVEL_DEBUG, TCR_LOG_LEVEL_INFO, TCR_LOG_LEVEL_WARN,
                                     TCR_LOG_LEVEL_ERROR};
const char* kSdkLogLevelNames[] = {"Trace", "Debug", "Info", "Warn", "Error"};
}  // namespace

void App::apply_sdk_log_level(TcrLogLevel level) {
  m_sdk_log_level = level;
  tcr_set_log_level(level);
  // SDK 的 TRACE/DEBUG 日志回调经 LOG_DEBUG 转发，而 Demo 自身日志门限默认是 Info；
  // 这里同步放开/收回门限，否则界面切到 Debug 后仍看不到 SDK 调试日志。
  Log::set_level(level <= TCR_LOG_LEVEL_DEBUG ? Log::Level::Debug : Log::Level::Info);
}

void App::render_sdk_log_level_combo(const char* id) {
  int cur = 0;
  for (int i = 0; i < (int)(sizeof(kSdkLogLevels) / sizeof(kSdkLogLevels[0])); ++i) {
    if (kSdkLogLevels[i] == m_sdk_log_level) {
      cur = i;
      break;
    }
  }
  if (ImGui::BeginCombo(id, kSdkLogLevelNames[cur])) {
    for (int i = 0; i < (int)(sizeof(kSdkLogLevels) / sizeof(kSdkLogLevels[0])); ++i) {
      if (ImGui::Selectable(kSdkLogLevelNames[i], i == cur)) apply_sdk_log_level(kSdkLogLevels[i]);
      if (i == cur) ImGui::SetItemDefaultFocus();
    }
    ImGui::EndCombo();
  }
}

#if defined(__APPLE__)
// 从 SDL_GetBasePath()（.app/Contents/Resources/）回溯到 .app 包路径。
static std::string mac_app_bundle_path() {
  char* bp = SDL_GetBasePath();
  std::string base = bp ? std::string(bp) : "";
  SDL_free(bp);
  size_t p = base.rfind("Contents/");
  if (p == std::string::npos) return "";
  std::string app = base.substr(0, p);
  while (!app.empty() && app.back() == '/') app.pop_back();
  // 带 quarantine 的 app 从 Finder 启动时，macOS 会把它挂到一个只读的
  // AppTranslocation 临时路径下运行；此时 SDL_GetBasePath() 返回的是临时路径，
  // 用 statfs 拿回 nullfs 的源路径，也就是用户实际存放 app 的位置（如 ~/Downloads）。
  if (app.find("/AppTranslocation/") != std::string::npos) {
    struct statfs st;
    if (statfs(app.c_str(), &st) == 0 && st.f_mntfromname[0] == '/') {
      app = st.f_mntfromname;
    }
  }
  return app;
}
#endif

void App::render_log_file_hint(bool full) {
#if defined(__APPLE__)
  std::string bundle = mac_app_bundle_path();
  if (bundle.empty()) return;
  // 下载的包带 com.apple.quarantine，macOS 会拦截或让 bundle 只读，
  // 导致日志文件写不出来；清除隔离属性后即可正常写入 Contents/MacOS/。
  std::string cmd = "xattr -cr \"" + bundle + "\"";
  if (full) {
    ImGui::TextUnformatted(
        "macOS: if the log file is not created, run this command first (or right-click the app -> Open):");
    ImGui::TextUnformatted(cmd.c_str());
  }
  static double copied_until = 0.0;
  bool copied = ImGui::GetTime() < copied_until;
  if (ImGui::Button(copied ? "Copied!" : (full ? "Copy command" : "Copy xattr cmd"))) {
    ImGui::SetClipboardText(cmd.c_str());
    copied_until = ImGui::GetTime() + 1.5;
  }
  if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", cmd.c_str());
#else
  (void)full;
#endif
}

// =============================================================================
// Page 1: Token
// =============================================================================

void App::render_token_page() {
  ImGuiIO& io = ImGui::GetIO();
  // 默认宽度 960；若日志提示/命令比窗口还长，按文本实际宽度撑开，保证单行显示。
  float win_w = 960.0f;
#if defined(__APPLE__)
  {
    std::string bundle = mac_app_bundle_path();
    if (!bundle.empty()) {
      const char* hint =
          "macOS: if the log file is not created, run this command first (or right-click the app -> Open):";
      std::string cmd = "xattr -cr \"" + bundle + "\"";
      float need = std::max(ImGui::CalcTextSize(hint).x, ImGui::CalcTextSize(cmd.c_str()).x) + 48.0f;
      win_w = std::min(io.DisplaySize.x, std::max(win_w, need));
    }
  }
#endif
  ImVec2 ws(win_w, 600);
  ImGui::SetNextWindowPos(ImVec2((io.DisplaySize.x - ws.x) * 0.5f, (io.DisplaySize.y - ws.y) * 0.5f), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ws, ImGuiCond_Always);
  ImGui::Begin(
      "##token", nullptr,
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);
  ImGui::TextColored(ImVec4(0.1f, 0.46f, 0.82f, 1), "TcrSDK ImGui Demo");
  ImGui::Separator();

  // 配置选择下拉框
  if (m_config_names.empty()) {
    ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "No config found in config/ directory");
  } else {
    ImGui::Text("Config:");
    ImGui::SameLine();
    if (ImGui::BeginCombo("##config_combo",
                          m_selected_config >= 0 ? m_config_names[m_selected_config].c_str() : "Select")) {
      for (int i = 0; i < (int)m_config_names.size(); ++i) {
        bool selected = (i == m_selected_config);
        if (ImGui::Selectable(m_config_names[i].c_str(), selected)) {
          select_config(i);
        }
        if (selected) ImGui::SetItemDefaultFocus();
      }
      ImGui::EndCombo();
    }

    // userId 可编辑输入框：留空则不传 user_id
    ImGui::Text("User ID:");
    ImGui::InputText("##user_id", m_user_id_buf, sizeof(m_user_id_buf));

    // instanceIds 可编辑输入框（默认值来自选中配置，用户可修改，支持多行）
    ImGui::Text("Instance IDs (comma-separated):");
    ImGui::InputTextMultiline("##instance_ids", m_instance_ids_buf, sizeof(m_instance_ids_buf), ImVec2(-1, 140),
                              ImGuiInputTextFlags_AllowTabInput);

    // gridCellWidth 可编辑输入框（默认值来自选中配置，用户可覆盖）
    ImGui::Text("Grid Cell Width (px):");
    ImGui::InputText("##grid_cell_width", m_grid_cell_width_buf, sizeof(m_grid_cell_width_buf));

    // TcrSdk 日志级别（Trace/Debug/Info/Warn/Error），连上后也可在顶部栏调整
    ImGui::Text("TcrSdk Log Level:");
    ImGui::SameLine();
    render_sdk_log_level_combo("##sdk_log_level");
    render_log_file_hint(true);

    ImGui::Text("BaseUrl: %s", m_config.base_url.c_str());
    ImGui::Text("ApiPath: %s", m_config.api_path.c_str());

    // 实时统计当前输入框中的实例数量
    size_t count = split_comma_separated(m_instance_ids_buf).size();
    ImGui::Text("Total instances: %zu", count);

    if (LocalBuildHooks* hooks = get_local_build_hooks()) {
      hooks->on_token_page_ui(this);
    }
  }

  if (!m_error_message.empty()) ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "%s", m_error_message.c_str());
  bool busy = (m_state == AppState::REQUESTING_TOKEN);
  if (busy) ImGui::BeginDisabled();
  if (ImGui::Button(busy ? "Requesting..." : "Create Access Token", ImVec2(ImGui::GetContentRegionAvail().x, 40)))
    request_token();
  if (busy) ImGui::EndDisabled();
  ImGui::End();
}

// =============================================================================
// Page 2: Multi-instance grid
// =============================================================================

void App::render_multi_stream_page(float dt) {
  ImGuiIO& io = ImGui::GetIO();

  // Top bar
  ImGui::SetNextWindowPos(ImVec2(0, 0));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, 44));
  ImGui::Begin(
      "##top", nullptr,
      ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
  if (ImGui::Button("Back")) {
    close_all_popups();
    close_session();
    m_state = AppState::TOKEN_PAGE;
  }
  ImGui::SameLine();
  int conn = 0;
  {
    std::lock_guard<std::mutex> lock(m_instance_offline_mutex);
    for (const auto& kv : m_instance_states)
      if (kv.second == InstanceState::Connected) conn++;
  }
  // InstanceOffline 不算 connected，保持计数语义为"会话已连接"
  ImGui::Text("Connected: %d/%zu | Streaming: %zu", conn, m_all_instance_ids.size(), m_current_streaming_ids.size());
  ImGui::SameLine(0, 20);
  if (ImGui::Button(m_checked_instances.size() == m_all_instance_ids.size() ? "Deselect All" : "Select All")) {
    if (m_checked_instances.size() == m_all_instance_ids.size())
      m_checked_instances.clear();
    else
      for (const auto& id : m_all_instance_ids) m_checked_instances.insert(id);
  }
  ImGui::SameLine();
  ImGui::Text("Sel: %zu", m_checked_instances.size());
  ImGui::SameLine(0, 20);
  if (m_checked_instances.empty()) ImGui::BeginDisabled();
  if (ImGui::Button("Sync Ops")) open_sync_popup(m_checked_instances);
  ImGui::SameLine();
  if (ImGui::Button("Copy instanceId")) {
    std::string ids;
    for (const auto& id : m_checked_instances) {
      if (!ids.empty()) ids += ",";
      ids += id;
    }
    ImGui::SetClipboardText(ids.c_str());
  }
  if (m_checked_instances.empty()) ImGui::EndDisabled();
  ImGui::SameLine(0, 20);
  ImGui::Text("TcrSdk Log:");
  ImGui::SameLine();
  render_sdk_log_level_combo("##top_sdk_log_level");
  ImGui::SameLine();
  render_log_file_hint(false);
  ImGui::End();

  // Grid
  float gt = 44, gb = io.DisplaySize.y - 28, gh = gb - gt;
  ImGui::SetNextWindowPos(ImVec2(0, gt));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, gh));
  ImGui::Begin("##grid", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

  // 固定格子尺寸（视频区 16:9），格子尺寸由 config.grid_cell_width 决定，
  // 列数/行数按窗口可用宽高动态计算，concurrentStreaming = cols * rows。
  const float cell_vw = (float)m_config.grid_cell_width;  // 视频区固定宽度
  const float cell_vh = cell_vw * 16.0f / 9.0f;           // 视频区固定高度
  const float cw = cell_vw + 12.0f;                       // 格子总宽（含左右内边距）
  // 底部状态条高度：显示实例 ID 时需要更高以容纳文本，否则只保留复选框/状态标签。
  const float bar_h = m_config.show_instance_id ? 30.0f : 18.0f;
  const float ch = cell_vh + bar_h;  // 格子总高（含底部状态条）
  const float sp = 6.0f;             // 格子间距
  const float vw = cell_vw;
  const float vh = cell_vh;

  float aw = ImGui::GetContentRegionAvail().x;
  // 检测窗口尺寸变化（resize）：若可用宽高变化，则重算并发上限。
  // 若新上限超过当前 session 的 SSRC 池，需要重建 session（更大的 concurrentStreamingInstances）。
  float grid_gh = gh;
  if (aw != m_last_grid_display_w || grid_gh != m_last_grid_display_h) {
    recompute_concurrent_streaming(aw, grid_gh);
    if (m_computed_concurrent > m_session_concurrent_limit) {
      rebuild_session_with_new_limit();
    }
  }
  int cols = m_grid.cols;

  // 可见行裁剪：实例列表可达数千条，而窗口一次只放得下十几行。
  // 不裁剪的话每帧都要为列表里每个实例做 5~6 次 map 查找 + 控件构建，
  // UI 耗时随列表长度线性增长（实测 620 条 0.68ms / 2831 条 1.39ms），
  // 和「同时出流多少路」无关，纯属浪费。这里只遍历滚动可见区内的行。
  const size_t total_cells = m_all_instance_ids.size();
  const int total_rows = cols > 0 ? (int)((total_cells + cols - 1) / cols) : 0;
  const float row_h = ch + sp;
  // scroll_grid_to 的请求在这里生效；SetScrollY 下一帧才反映到 GetScrollY，之后走正常的滚动防抖切流
  if (m_pending_scroll_y >= 0) {
    ImGui::SetScrollY(m_pending_scroll_y);
    m_pending_scroll_y = -1;
  }
  const float scroll_y = ImGui::GetScrollY();
  m_grid.row_h = row_h;
  m_grid.view_h = gh;
  m_grid.scroll_y = scroll_y;
  // 上下各多画一行，避免滚动时边缘闪烁
  int first_row = std::max(0, (int)(scroll_y / row_h) - 1);
  int last_row = std::min(total_rows, (int)((scroll_y + gh) / row_h) + 2);

  // 用一个占位 Dummy 把被跳过的前置行高度补回来，保证滚动条范围和滚动位置不变
  if (first_row > 0) ImGui::Dummy(ImVec2(1, first_row * row_h));

  const size_t begin_idx = (size_t)first_row * cols;
  const size_t end_idx = std::min(total_cells, (size_t)last_row * cols);
  m_diag.on_grid_cells_drawn((int)(end_idx - begin_idx));

  // 渲染可见区实例（带滚动），滚动时切流到可见区。concurrentStreaming 作为同时出流上限。
  for (size_t i = begin_idx; i < end_idx; ++i) {
    if (i > begin_idx && (i % cols) != 0) ImGui::SameLine(0, sp);

    const std::string& id = m_all_instance_ids[i];
    bool ck = m_checked_instances.count(id) > 0;

    ImGui::PushID((int)i);
    ImGui::BeginGroup();

    ImVec2 c0 = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRect(c0, ImVec2(c0.x + cw, c0.y + ch), IM_COL32(60, 60, 60, 255));

    VideoRenderer* r = m_instance_renderers.count(id) ? m_instance_renderers[id] : nullptr;
    if (r && r->has_frame()) {
      float tw = (float)r->frame_width(), th = (float)r->frame_height();
      float sc = std::min(vw / tw, vh / th);
      ImVec2 isz(tw * sc, th * sc);
      float px = (vw - isz.x) * 0.5f, py = (vh - isz.y) * 0.5f;
      ImGui::SetCursorScreenPos(ImVec2(c0.x + 6 + px, c0.y + py));
      ImGui::Image((ImTextureID)(intptr_t)r->get_texture_id(), isz, ImVec2(0, 1), ImVec2(1, 0));
      if (ImGui::IsItemClicked(0)) open_instance_popup(id);
    } else {
      ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(c0.x + 1, c0.y + 1), ImVec2(c0.x + vw, c0.y + vh),
                                                IM_COL32(30, 30, 30, 255));
      // 小流没画面不代表大流拉不到：占位区也要可点击，用于验证单实例大流是否正常
      ImGui::SetCursorScreenPos(ImVec2(c0.x + 1, c0.y + 1));
      ImGui::InvisibleButton("##cell_click", ImVec2(vw, vh));
      if (ImGui::IsItemClicked(0)) open_instance_popup(id);
    }

    ImGui::SetCursorScreenPos(ImVec2(c0.x + 4, c0.y + vh + 2));

    // 文本只用于展示，与画面渲染完全解耦：
    // 画面显示只看 VideoRenderer::has_frame()，不看这里推导出的任何状态。
    // 优先级：有帧 > 服务端给的失败原因 > 会话/出流状态。
    InstanceState st = InstanceState::Offline;
    std::string label;
    ImVec4 label_color(1, .3f, .3f, 1);
    {
      std::lock_guard<std::mutex> lock(m_instance_offline_mutex);
      bool timeline_has_frame = false;
      {
        std::lock_guard<std::mutex> fl(m_frame_stat_mutex);
        auto it = m_frame_count_total.find(id);
        timeline_has_frame = (it != m_frame_count_total.end() && it->second > 0);
      }
      auto reason_it = m_instance_fail_reason.find(id);
      if (timeline_has_frame) {
        // 有帧说明实际在出流，不管服务端之前回过什么，都显示 On
        st = InstanceState::Connected;
        label = "On";
        label_color = ImVec4(.3f, 1, .3f, 1);
      } else if (reason_it != m_instance_fail_reason.end() && !reason_it->second.empty()) {
        // 直接展示服务端返回的原因原文（如 "instance offline"），不在此做映射改写
        st = InstanceState::InstanceOffline;
        label = reason_it->second;
        label_color = ImVec4(.55f, .55f, .55f, 1);
      } else {
        auto sit = m_instance_states.find(id);
        if (sit != m_instance_states.end()) st = sit->second;
        switch (st) {
          case InstanceState::Connected:
            label = "On";
            label_color = ImVec4(.3f, 1, .3f, 1);
            break;
          case InstanceState::Connecting:
            label = "未出流";
            label_color = ImVec4(1, 1, .3f, 1);
            break;
          default:
            label = "Off";
            label_color = ImVec4(1, .3f, .3f, 1);
            break;
        }
      }
    }

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(1, 1));
    bool c = ck;
    if (ImGui::Checkbox("##cb", &c)) {
      if (c)
        m_checked_instances.insert(id);
      else
        m_checked_instances.erase(id);
    }
    ImGui::PopStyleVar();
    ImGui::SameLine();
    ImGui::TextColored(label_color, "%s", label.c_str());
    if (m_config.show_instance_id) {
      ImGui::SameLine();
      std::string sid = id.size() > 16 ? "..." + id.substr(id.size() - 13) : id;
      ImGui::TextColored(ImVec4(.5f, .5f, .5f, 1), "%s", sid.c_str());
    }

    ImGui::SetCursorScreenPos(ImVec2(c0.x, c0.y + ch));
    ImGui::Dummy(ImVec2(cw, 0));
    ImGui::EndGroup();
    ImGui::PopID();
  }

  // 补回被跳过的后置行高度，否则滚动条会认为内容只到可见区底部
  if (last_row < total_rows) ImGui::Dummy(ImVec2(1, (total_rows - last_row) * row_h));

  // Scroll debounce：滚动时切流到当前可见区（受 concurrentStreaming 上限截断）。
  float cs = ImGui::GetScrollY();
  if (cs != m_prev_scroll_y) {
    m_scroll_dirty = true;
    m_debounce_timer = 0;
    m_prev_scroll_y = cs;
  }
  if (m_scroll_dirty) {
    m_debounce_timer += dt;
    if (m_debounce_timer >= 0.5f) {
      auto vis = calculate_visible_instances(cs, gh, ch);
      std::set<std::string> vs(vis.begin(), vis.end());
      if (vs != m_current_streaming_ids && !vis.empty()) switch_streaming_instances(vis);
      m_scroll_dirty = false;
    }
  }
  // 兜底：首屏出流实例已随 access_multi_stream_ex 下发并预置到 m_current_streaming_ids，
  // 正常路径不会进这里；只在出流集合被意外清空时按可见区补一次。
  if (m_current_streaming_ids.empty() && !m_all_instance_ids.empty()) {
    auto vis = calculate_visible_instances(0, gh, ch);
    if (!vis.empty()) switch_streaming_instances(vis);
  }
  ImGui::End();

  // Status bar
  ImGui::SetNextWindowPos(ImVec2(0, io.DisplaySize.y - 28));
  ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, 28));
  ImGui::Begin(
      "##st", nullptr,
      ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar);
  ImGui::Text("Instances: %zu | Connected: %d | Streaming: %zu | Selected: %zu | Popups: %zu",
              m_all_instance_ids.size(), conn, m_current_streaming_ids.size(), m_checked_instances.size(),
              m_popups.size());
  ImGui::End();
}

// =============================================================================
// 查询与操作接口（Automation / Diagnostics 只通过这些访问 App）
// =============================================================================

int App::concurrent_limit() const {
  return m_computed_concurrent > 0 ? m_computed_concurrent : m_config.concurrent_streaming;
}

bool App::is_rendered(const std::string& instance_id) const {
  auto it = m_instance_renderers.find(instance_id);
  return it != m_instance_renderers.end() && it->second && it->second->has_frame();
}

std::string App::fail_reason(const std::string& instance_id) {
  std::lock_guard<std::mutex> lock(m_instance_offline_mutex);
  auto it = m_instance_fail_reason.find(instance_id);
  return it == m_instance_fail_reason.end() ? std::string() : it->second;
}

std::map<std::string, uint64_t> App::frame_totals() {
  std::lock_guard<std::mutex> lock(m_frame_stat_mutex);
  return m_frame_count_total;
}

std::map<std::string, uint64_t> App::take_window_frame_counts() {
  std::lock_guard<std::mutex> lock(m_frame_stat_mutex);
  std::map<std::string, uint64_t> out;
  out.swap(m_frame_count_window);
  return out;
}

void App::set_token_page_inputs(const char* ids, int grid_cell_width) {
  if (ids) {
    std::memset(m_instance_ids_buf, 0, sizeof(m_instance_ids_buf));
    std::strncpy(m_instance_ids_buf, ids, sizeof(m_instance_ids_buf) - 1);
  }
  if (grid_cell_width > 0) {
    snprintf(m_grid_cell_width_buf, sizeof(m_grid_cell_width_buf), "%d", grid_cell_width);
  }
}

void App::request_close_popups() {
  for (auto* pw : m_popups) pw->close_requested = true;
}
