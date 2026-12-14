# Cross-compile toolchain for Linux ARM64 (R36S / ArkOS / ROCKNIX class devices).
# Usage (inside Debian/WSL or any Linux host with the cross compiler installed):
#   cmake -S . -B build-r36s -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-linux-gnu.cmake -G Ninja
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
