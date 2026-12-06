#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build in Docker only: the toolchain, the SDK files and Python live in an image (docker/Dockerfile), the host needs
# nothing but Docker. The output lands in build/ as with build.sh.
#   ./docker-build.sh [build.sh options]          e.g.  BOARD=smk37 SNOOP37=1 ./docker-build.sh
#   ./docker-build.sh --tests                     tests/run_tests.sh in the image (after a build)
#   ./docker-build.sh --shell                     a shell in the image, the tree at /work
#   SLOOP_IMAGE (default sloop-build) names the image; REBUILD_IMAGE=1 builds it again (a new toolchain).
# The build options build.sh reads (BOARD, MODEL, SNOOP37, FELUCCA_*) pass through.
set -e
cd "$(dirname "$0")"
IMAGE="${SLOOP_IMAGE:-sloop-build}"

docker info >/dev/null 2>&1 || { echo "docker-build.sh: Docker is not running"; exit 1; }
SDK_TAG=AC79NN_SDK_V1.2.1_2023-12-13
SDK_FILES="uboot.boot cfg_tool.bin cfg/eq_cfg_hw.bin"
missing=0
for f in $SDK_FILES; do [ -f "docker/sdk/$f" ] || missing=1; done
if [ $missing = 1 ]; then                       # the three SDK files, by a sparse git checkout on the host (git only)
    echo "docker-build.sh: fetching the AC79 SDK files ($SDK_TAG) from gitee.com"
    tmp="$(mktemp -d)"
    trap 'rm -rf "$tmp"' EXIT
    git clone -q --depth 1 --branch "$SDK_TAG" --filter=blob:none --no-checkout \
        https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git "$tmp/sdk"
    git -C "$tmp/sdk" sparse-checkout set --no-cone $(for f in $SDK_FILES; do printf '/cpu/wl82/tools/%s ' "$f"; done)
    git -C "$tmp/sdk" checkout -q
    mkdir -p docker/sdk/cfg
    for f in $SDK_FILES; do cp "$tmp/sdk/cpu/wl82/tools/$f" "docker/sdk/$f"; done
    rm -rf "$tmp"
    trap - EXIT
fi
if [ "${REBUILD_IMAGE:-0}" = 1 ] || ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
    docker build --platform linux/amd64 -t "$IMAGE" docker
fi

ENVS=""
for v in BOARD MODEL SNOOP37 FELUCCA_FLASH FELUCCA_OTA FELUCCA_CDC FELUCCA_UAC FELUCCA_UART GOLDEN_UPDATE BUDGET_UPDATE VERBOSE; do
    eval "[ -n \"\${$v+x}\" ]" && ENVS="$ENVS -e $v"
done
TTY=""
[ -t 0 ] && [ -t 1 ] && TTY="-it"

case "$1" in
    --tests) shift; CMD="sh tests/run_tests.sh" ;;
    --shell) shift; CMD="bash" ;;
    *) CMD="sh build.sh" ;;
esac
# shellcheck disable=SC2086
exec docker run --rm $TTY --platform linux/amd64 --user "$(id -u):$(id -g)" $ENVS \
    -v "$PWD:/work" -w /work "$IMAGE" $CMD "$@"
