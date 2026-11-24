#!/usr/bin/env bash
set -euo pipefail
if (($#)); then
    echo 'Usage: bash demos/aarch64_qemu/build/build_app.sh' >&2
    exit 2
fi

HERE=$(cd -- "$(dirname -- "$0")" && pwd)
DEMO=$(cd "$HERE/.." && pwd)
UNI=$(cd "$DEMO/../.." && pwd)
if [[ -z ${TOOLCHAIN_PATH:-} ]]; then
    if ! compiler=$(type -P aarch64-none-elf-gcc); then
        echo 'Set TOOLCHAIN_PATH or put aarch64-none-elf-gcc on PATH' >&2
        exit 1
    fi
    TOOLCHAIN_PATH=$(cd -- "$(dirname -- "$compiler")/.." && pwd)
fi
export TOOLCHAIN_PATH
export PATH="$TOOLCHAIN_PATH/bin:$PATH"
JOBS=${JOBS:-8}
CONFIG_DIR="$UNI/build/uniproton_config/config_armv8_aarch64_qemu"
BUILD_DIR="$HERE/aarch64_qemu"

if [[ ! -x $TOOLCHAIN_PATH/bin/aarch64-none-elf-gcc ]]; then
    printf 'Missing aarch64-none-elf-gcc under TOOLCHAIN_PATH=%s\n' "$TOOLCHAIN_PATH" >&2
    exit 1
fi
if [[ -z ${BOUNDSCHECK_SOURCE_DIR:-} ]]; then
    BOUNDSCHECK_SOURCE_DIR="$HERE/libboundscheck"
    if [[ ! -d $BOUNDSCHECK_SOURCE_DIR ]]; then
        git clone https://atomgit.com/openeuler/libboundscheck.git "$BOUNDSCHECK_SOURCE_DIR"
    fi
fi
cp -a "$BOUNDSCHECK_SOURCE_DIR/include/." "$UNI/platform/libboundscheck/include/"
cp -a "$BOUNDSCHECK_SOURCE_DIR/src/." "$UNI/platform/libboundscheck/src/"
(cd "$UNI" && python3 build.py aarch64_qemu)

bash "$HERE/../../common/libmica/build_openamp.sh" "$HERE" baremetal \
    bc129a1369f57e8d84b8786d0dc8db5e5427c654

cmake -S "$DEMO" -B "$BUILD_DIR" \
    -DCMAKE_TOOLCHAIN_FILE="$HERE/uniproton_arm64_gcc.cmake" \
    -DMICA_INSTALL_PREFIX="$HERE/mica-install" \
    -DMICA_OPENAMP_ROOT="$HERE/open-amp/output/usr/local" \
    -DMICA_LIBMETAL_ROOT="$HERE/libmetal/output/usr/local" \
    -DUNIPROTON_INCLUDE_DIRS="$UNI/src/include/uapi;$CONFIG_DIR;$UNI/output/libc/include;$UNI/platform/libboundscheck/include"
cmake --build "$BUILD_DIR" --target aarch64_qemu -j "$JOBS"
cp "$BUILD_DIR/aarch64_qemu.elf" "$BUILD_DIR/aarch64_qemu.map" "$HERE/"
"$TOOLCHAIN_PATH/bin/aarch64-none-elf-objcopy" -O binary "$HERE/aarch64_qemu.elf" "$HERE/aarch64_qemu.bin"
