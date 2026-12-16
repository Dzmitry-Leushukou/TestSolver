# Usage: cmake -D SOURCE=<file> -D TARGET=<file> -P CopyIfMissing.cmake
# Copies SOURCE to TARGET only if TARGET does not exist yet.

if(NOT EXISTS "${TARGET}")
    file(COPY_FILE "${SOURCE}" "${TARGET}")
    message(STATUS "Created ${TARGET}: open it and fill in your settings")
endif()
