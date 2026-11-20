#!/usr/bin/env bash
set -euo pipefail
HERE=$(cd -- "$(dirname -- "$0")" && pwd)
export TOOLCHAIN_PATH=${TOOLCHAIN_PATH:-/opt/buildtools/gcc-arm-10.3-2021.07-x86_64-aarch64-none-elf}
exec bash "$HERE/../../common/libmica/build_openamp.sh" "$HERE" xen \
    c1707dd7ef8879915965d6bba91aed9f1e7df305
