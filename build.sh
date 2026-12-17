#!/usr/bin/env sh
# Builds TestSolver on macOS and Linux:  ./build.sh
# Result: bin/TestSolver, bin/HotkeyFinder and bin/.env

set -e
cd "$(dirname "$0")"

if ! command -v cmake >/dev/null 2>&1; then
    echo "[ERROR] CMake not found."
    echo "        macOS:  brew install cmake"
    echo "        Ubuntu: sudo apt install cmake g++"
    exit 1
fi

# Ninja builds faster; plain Makefiles work too.
if command -v ninja >/dev/null 2>&1; then
    set -- -G Ninja
fi

if ! cmake -S . -B build -DCMAKE_BUILD_TYPE=Release "$@" || ! cmake --build build --parallel; then
    echo
    echo "[ERROR] Build failed, see the messages above."
    echo "        On Ubuntu/Debian, install the libraries first (see README.md)."
    exit 1
fi

echo
echo "============================================================"
echo " Done!  Program:  bin/TestSolver"
echo " To find the text of a key combination: bin/HotkeyFinder"
echo " Now open bin/.env, fill in your settings, then run the program."
echo "============================================================"
