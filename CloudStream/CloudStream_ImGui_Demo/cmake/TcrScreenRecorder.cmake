# =============================================================
# TcrScreenRecorder.cmake
# Shared FFmpeg lookup and screen-recorder build rules for the
# CloudStream ImGui Demo. Included by both:
#   - cloudgame-windows-sdk/CloudStream/CloudStream_ImGui_Demo/CMakeLists.txt
#   - TcrSdkProject/Demo/CloudStream_ImGui/CMakeLists.txt
#
# Inputs (must be set before include()):
#   DEMO_SRC_DIR       : directory containing screen_recorder.cpp and video_source_*.cpp
#   TCRSDK_INCLUDE_DIR : directory containing tcr_c_api.h / tcr_types.h
#
# Outputs:
#   DEMO_HAVE_RECORDER : ON when the recorder target was created
#   target tcr_screen_recorder
#
# The caller must remove ${TCR_DEMO_RECORDER_SOURCES} from its executable
# source list, and call tcr_demo_link_recorder(<target>) after add_executable().
#
# FFmpeg is a hard requirement: if it cannot be found, configuration fails
# with an English error message.
# =============================================================

set(TCR_DEMO_RECORDER_SOURCES
    "${DEMO_SRC_DIR}/screen_recorder.cpp"
    "${DEMO_SRC_DIR}/video_source_soft.cpp"
    "${DEMO_SRC_DIR}/video_source_hard.cpp"
)

option(DEMO_ENABLE_RECORDER "Build the popup recording feature (requires system FFmpeg)" ON)

if(NOT DEMO_ENABLE_RECORDER)
    set(DEMO_HAVE_RECORDER OFF)
else()

# ---- FFmpeg discovery: explicit FFMPEG_ROOT -> pkg-config ----
set(_TCR_FFMPEG_TARGET "")
if(FFMPEG_ROOT)
    find_path(TCR_FFMPEG_INCLUDE_DIR libavformat/avformat.h PATHS "${FFMPEG_ROOT}/include" NO_DEFAULT_PATH)
    set(_TCR_FFMPEG_LIBS "")
    foreach(_lib avformat avcodec avutil swscale swresample)
        find_library(TCR_${_lib}_LIB ${_lib} PATHS "${FFMPEG_ROOT}/lib" NO_DEFAULT_PATH)
        if(TCR_${_lib}_LIB)
            list(APPEND _TCR_FFMPEG_LIBS "${TCR_${_lib}_LIB}")
        endif()
    endforeach()
    # 静态 FFmpeg（libavcodec.a）内部引用 libx264 符号，链接时需一并带上。
    # 动态 FFmpeg 的 libavcodec 自带依赖，不会命中这里。
    find_library(TCR_x264_LIB x264 PATHS "${FFMPEG_ROOT}/lib" NO_DEFAULT_PATH)
    if(TCR_x264_LIB)
        list(APPEND _TCR_FFMPEG_LIBS "${TCR_x264_LIB}")
    endif()
    set(_TCR_FFMPEG_MISSING "")
    if(NOT TCR_FFMPEG_INCLUDE_DIR)
        list(APPEND _TCR_FFMPEG_MISSING "include/libavformat/avformat.h")
    endif()
    foreach(_lib avformat avcodec avutil swscale swresample)
        if(NOT TCR_${_lib}_LIB OR NOT EXISTS "${TCR_${_lib}_LIB}")
            list(APPEND _TCR_FFMPEG_MISSING "lib/${_lib}")
        endif()
    endforeach()
    if(_TCR_FFMPEG_MISSING)
        message(FATAL_ERROR
            "FFmpeg development libraries not found under FFMPEG_ROOT=${FFMPEG_ROOT}. "
            "Missing: ${_TCR_FFMPEG_MISSING}. Expected <prefix>/include and <prefix>/lib with FFmpeg headers/libraries.")
    endif()
    add_library(tcr_ffmpeg INTERFACE IMPORTED)
    set_target_properties(tcr_ffmpeg PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${TCR_FFMPEG_INCLUDE_DIR}"
        INTERFACE_LINK_LIBRARIES "${_TCR_FFMPEG_LIBS}"
    )
    set(_TCR_FFMPEG_TARGET tcr_ffmpeg)
else()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(FFMPEG IMPORTED_TARGET libavformat libavcodec libavutil libswscale libswresample)
    endif()
    if(FFMPEG_FOUND AND TARGET PkgConfig::FFMPEG)
        set(_TCR_FFMPEG_TARGET PkgConfig::FFMPEG)
    else()
        message(FATAL_ERROR
            "FFmpeg development libraries not found. The ImGui Demo requires system FFmpeg >= 5.1 "
            "(libavformat, libavcodec, libavutil, libswscale, libswresample; libx264 at runtime). "
            "Install the FFmpeg development package (for example 'brew install ffmpeg' on macOS, "
            "'apt-get install libavformat-dev libavcodec-dev libavutil-dev libswscale-dev libswresample-dev' "
            "on Linux, or an FFmpeg shared/dev build on Windows) so that pkg-config can find it, "
            "or pass -DFFMPEG_ROOT=<prefix> where <prefix>/include and <prefix>/lib contain the FFmpeg files.")
    endif()
endif()
message(STATUS "FFmpeg found (${_TCR_FFMPEG_TARGET}): recorder enabled")

# libwebrtc.a embeds a static FFmpeg (2700+ global av*/sws*/swr* symbols). Linking
# system FFmpeg into the same executable would collide with WebRTC's bundled FFmpeg:
# on Apple it rebinds WebRTC's decoder to the system dylib (ABI mismatch); on Windows
# with a static TcrSdk it produces unresolved ff_* / duplicate av_* symbols.
# Therefore:
#   - Apple: recorder is always a separate dylib that does not export FFmpeg symbols.
#   - Windows with a static TcrSdk linked into the executable: caller sets
#     DEMO_RECORDER_SHARED=ON so the recorder becomes a DLL (same isolation as Apple).
#   - Otherwise (Linux, Windows with prebuilt TcrSdk.dll): STATIC library, which also
#     keeps FFmpeg include paths isolated from WebRTC's bundled old FFmpeg headers.
if(APPLE OR (WIN32 AND DEMO_RECORDER_SHARED))
    add_library(tcr_screen_recorder SHARED ${TCR_DEMO_RECORDER_SOURCES})
    set_target_properties(tcr_screen_recorder PROPERTIES
        CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON
        INSTALL_RPATH "@executable_path"
        BUILD_WITH_INSTALL_RPATH TRUE
    )
    target_include_directories(tcr_screen_recorder PRIVATE
        "${DEMO_SRC_DIR}" "${TCRSDK_INCLUDE_DIR}")
    if(APPLE)
        find_library(COREVIDEO_FRAMEWORK CoreVideo REQUIRED)
        target_link_libraries(tcr_screen_recorder PRIVATE ${_TCR_FFMPEG_TARGET} ${COREVIDEO_FRAMEWORK})
        # Place next to the executable inside ImGui_Demo.app/Contents/MacOS.
        set_target_properties(tcr_screen_recorder PROPERTIES
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/ImGui_Demo.app/Contents/MacOS"
            INSTALL_NAME_DIR "@executable_path"
        )
        file(WRITE "${CMAKE_BINARY_DIR}/recorder_hidden_syms.txt" "_av*\n_sws*\n_swr*\n")
        target_link_options(tcr_screen_recorder PRIVATE
            "-Wl,-unexported_symbols_list,${CMAKE_BINARY_DIR}/recorder_hidden_syms.txt")
    else()
        set_target_properties(tcr_screen_recorder PROPERTIES
            WINDOWS_EXPORT_ALL_SYMBOLS ON
        )
        target_link_libraries(tcr_screen_recorder PRIVATE ${_TCR_FFMPEG_TARGET})
    endif()
else()
    add_library(tcr_screen_recorder STATIC ${TCR_DEMO_RECORDER_SOURCES})
    set_target_properties(tcr_screen_recorder PROPERTIES
        CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON
        POSITION_INDEPENDENT_CODE ON
    )
    target_include_directories(tcr_screen_recorder PRIVATE
        "${DEMO_SRC_DIR}" "${TCRSDK_INCLUDE_DIR}")
    target_link_libraries(tcr_screen_recorder PRIVATE ${_TCR_FFMPEG_TARGET})
endif()
set(DEMO_HAVE_RECORDER ON)

function(tcr_demo_link_recorder target_name)
    target_compile_definitions(${target_name} PRIVATE IMGUI_DEMO_ENABLE_RECORDER=1)
    target_link_libraries(${target_name} PRIVATE tcr_screen_recorder)
    if(APPLE OR (WIN32 AND DEMO_RECORDER_SHARED))
        add_dependencies(${target_name} tcr_screen_recorder)
    endif()
    if(APPLE)
        # 用 @executable_path 让 dyld 在 app 自己的 Contents/MacOS 里找录制库，
        # 避免把构建机目录写进 LC_RPATH 导致产物拷到别的 Mac 上启动即缺库。
        target_link_options(${target_name} PRIVATE
            "-Wl,-rpath,@executable_path")
    endif()
endfunction()

endif()
