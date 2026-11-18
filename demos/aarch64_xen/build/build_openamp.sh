#!/usr/bin/env bash
set -euo pipefail
HERE=$(cd -- "$(dirname -- "$0")" && pwd)
exec bash "$HERE/../../common/libmica/build_openamp.sh" "$HERE" xen \
    c1707dd7ef8879915965d6bba91aed9f1e7df305
