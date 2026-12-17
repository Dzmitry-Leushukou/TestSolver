cmake_minimum_required(VERSION 3.24)

# Screen capture on macOS uses SCScreenshotManager, available since macOS 14.
set(CMAKE_OSX_DEPLOYMENT_TARGET "14.0" CACHE STRING "Minimum macOS version")

project(TestSolver
    VERSION 0.1.0
    DESCRIPTION "Hotkey -> screenshot -> vision LLM -> console"
    LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(Dependencies)

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------

set(COMMON_SOURCES
    src/main.cpp
    src/app/assistant.cpp
    src/app/request_worker.cpp
    src/ai/chat_client.cpp
    src/common/console.cpp
    src/common/local_time.cpp
    src/config/config.cpp
    src/config/dotenv.cpp
    src/encoding/base64.cpp
    src/encoding/png.cpp
    src/hotkey/hotkey.cpp
    src/hotkey/hotkey_listener.cpp
    src/net/http_client.cpp
    src/overlay/overlay_settings.cpp
)

if(WIN32)
    set(PLATFORM_SOURCES
        src/capture/screen_capture_windows.cpp
        src/overlay/overlay_windows.cpp
        src/platform/platform_windows.cpp)
elseif(APPLE)
    set(PLATFORM_SOURCES
        src/capture/screen_capture_macos.mm
        src/overlay/overlay_unsupported.cpp
        src/platform/platform_macos.cpp)
else()
    set(PLATFORM_SOURCES
        src/capture/screen_capture_x11.cpp
        src/overlay/overlay_unsupported.cpp
        src/platform/platform_linux.cpp)
endif()

add_executable(TestSolver ${COMMON_SOURCES} ${PLATFORM_SOURCES})
target_include_directories(TestSolver PRIVATE src)

# The finished program always lands in <project>/bin, whatever the generator.
# ($<0:> stops multi-config generators from adding a Release/Debug subfolder.)
set_target_properties(TestSolver PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/bin/$<0:>")

target_link_libraries(TestSolver PRIVATE
    CURL::libcurl
    nlohmann_json::nlohmann_json
    stb
    uiohook)

# ---------------------------------------------------------------------------
# Platform specifics
# ---------------------------------------------------------------------------

if(WIN32)
    # Windows 10+ API surface (SetProcessDpiAwarenessContext etc.).
    target_compile_definitions(TestSolver PRIVATE
        _WIN32_WINNT=0x0A00 WINVER=0x0A00 NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
    target_link_libraries(TestSolver PRIVATE user32 gdi32 gdiplus dwmapi)
    if(MINGW)
        # Ship a single self-contained exe: no libstdc++/libgcc DLLs next to it.
        target_link_options(TestSolver PRIVATE -static)
    endif()
elseif(APPLE)
    set_source_files_properties(src/capture/screen_capture_macos.mm
        PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
    target_link_libraries(TestSolver PRIVATE
        "-framework Foundation"
        "-framework CoreGraphics"
        "-framework ScreenCaptureKit")
else()
    find_package(X11 REQUIRED)
    if(NOT X11_Xrandr_FOUND)
        message(FATAL_ERROR "libXrandr development files are required")
    endif()
    target_link_libraries(TestSolver PRIVATE X11::X11 X11::Xrandr)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(TestSolver PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(TestSolver PRIVATE /W4 /utf-8)
endif()

# Put a ready-to-edit .env next to the program on the first build.
# An existing .env is never overwritten.
add_custom_command(TARGET TestSolver POST_BUILD
    COMMAND ${CMAKE_COMMAND}
        -D "SOURCE=${PROJECT_SOURCE_DIR}/.env.example"
        -D "TARGET=$<TARGET_FILE_DIR:TestSolver>/.env"
        -P "${PROJECT_SOURCE_DIR}/cmake/CopyIfMissing.cmake")
