# Third-party dependencies, fetched at configure time.
#
#   libcurl        HTTP(S) client          (system package if found, else built from source)
#   nlohmann_json  JSON                    (header-only)
#   stb            PNG encoder             (header-only, stb_image_write.h)
#   libuiohook     global keyboard hook    (Windows / macOS / X11)

include(FetchContent)

# All third-party code is linked statically into the executable.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING     OFF CACHE BOOL "" FORCE)

# --- nlohmann_json ----------------------------------------------------------

FetchContent_Declare(nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# --- stb (no CMake project, we wrap the header ourselves) -------------------

# All sources are plain archive downloads, so Git is not needed to build.

FetchContent_Declare(stb
    URL https://github.com/nothings/stb/archive/21866938dc8288aec83f31bb02e655a0d3847cd7.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR this-directory-does-not-exist)  # populate only, no add_subdirectory

# --- libuiohook --------------------------------------------------------------

FetchContent_Declare(uiohook
    URL https://github.com/kwhat/libuiohook/archive/refs/tags/1.2.2.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

if(WIN32)
    # libuiohook looks for "Advapi32" with find_library, which fails under MinGW.
    # Passing the plain library name lets the linker resolve it.
    set(ADVAPI32 advapi32 CACHE STRING "" FORCE)
endif()

FetchContent_MakeAvailable(nlohmann_json stb uiohook)

add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE "${stb_SOURCE_DIR}")

# --- libcurl -----------------------------------------------------------------

find_package(CURL QUIET)

if(CURL_FOUND)
    message(STATUS "Using system libcurl ${CURL_VERSION_STRING}")
else()
    message(STATUS "System libcurl not found, building it from source")

    # Minimal HTTPS-only build: no compression, no IDN, no SSH, no other protocols.
    foreach(protocol DICT FILE FTP GOPHER IMAP IPFS MQTT POP3 RTSP SMTP TELNET TFTP WEBSOCKETS)
        set(CURL_DISABLE_${protocol} ON CACHE BOOL "" FORCE)
    endforeach()

    set(BUILD_CURL_EXE      OFF CACHE BOOL "" FORCE)
    set(BUILD_STATIC_LIBS   ON  CACHE BOOL "" FORCE)
    set(BUILD_LIBCURL_DOCS  OFF CACHE BOOL "" FORCE)
    set(BUILD_MISC_DOCS     OFF CACHE BOOL "" FORCE)
    set(ENABLE_CURL_MANUAL  OFF CACHE BOOL "" FORCE)
    set(BUILD_EXAMPLES      OFF CACHE BOOL "" FORCE)
    set(CURL_DISABLE_LDAP   ON  CACHE BOOL "" FORCE)
    set(CURL_USE_LIBPSL     OFF CACHE BOOL "" FORCE)
    set(CURL_USE_LIBSSH2    OFF CACHE BOOL "" FORCE)
    set(USE_NGHTTP2         OFF CACHE BOOL "" FORCE)
    set(USE_LIBIDN2         OFF CACHE BOOL "" FORCE)
    set(CURL_ZLIB           OFF CACHE STRING "" FORCE)
    set(CURL_BROTLI         OFF CACHE STRING "" FORCE)
    set(CURL_ZSTD           OFF CACHE STRING "" FORCE)

    if(WIN32)
        # Native Windows TLS: uses the system certificate store, no OpenSSL needed.
        set(CURL_USE_SCHANNEL ON  CACHE BOOL "" FORCE)
        set(CURL_USE_OPENSSL  OFF CACHE BOOL "" FORCE)
    endif()

    FetchContent_Declare(curl
        URL https://github.com/curl/curl/releases/download/curl-8_24_0/curl-8.24.0.tar.xz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(curl)
endif()
