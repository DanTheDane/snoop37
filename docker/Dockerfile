# SPDX-License-Identifier: GPL-3.0-only
# The whole SLOOP / Snoop37 build in one linux/amd64 image: the JieLi toolchain, the three AC79 SDK files the package
# needs, Python 3 with Pillow and a host C compiler (tests/run_tests.sh). Nothing is installed on the host.
# Built and run by docker-build.sh at the top of the tree (see BUILDING.md). Inside the image the toolchain runs
# natively (Linux x86-64; Rosetta / QEMU on an Apple silicon Mac), so build.sh needs no Docker of its own.
FROM debian:bookworm-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends ca-certificates curl xz-utils python3 python3-pil gcc libc6-dev \
 && rm -rf /var/lib/apt/lists/*

# JieLi's Linux toolchain (clang 4.0.1 for pi32v2), as tools/get_toolchain.sh fetches it
RUN mkdir -p /opt/jieli \
 && curl -fL --retry 3 https://pkgman.jieliapp.com/s/linux-toolchain | tar -xJ -C /opt/jieli \
 && ln -sfn "$(ls -d /opt/jieli/jieli-linux-toolchains-* | sort | tail -1)" /opt/jieli/toolchain \
 && test -x /opt/jieli/toolchain/pi32v2/bin/clang

# AC79NN_SDK_V1.2.1 (Apache-2.0): only the three files of cpu/wl82/tools the package uses, fetched on the host by
# docker-build.sh into docker/sdk/ (gitee.com is not always reachable from Docker's network), checked against
# tools/build.py SDK_SHA256
COPY sdk/ /opt/ac79/cpu/wl82/tools/
RUN cd /opt/ac79/cpu/wl82/tools \
 && printf '%s  %s\n' \
      4e3b4c220dc96641cb5a723f41e68ce41d5261ae9434bb33fbd7f2c59976ded4 uboot.boot \
      276579954f076886a6a7694f65dc71c034a63a2c204b76749065c0ac7b010d1b cfg_tool.bin \
      41167491bffed4651750719c973d2758adeb9021a5670d02d6a53c85ed80ea7d cfg/eq_cfg_hw.bin \
    | sha256sum -c -

ENV JIELI_TOOLCHAIN=/opt/jieli/toolchain \
    AC79_SDK=/opt/ac79 \
    JIELI_DOCKER=0 \
    HOME=/tmp \
    PYTHONDONTWRITEBYTECODE=1
WORKDIR /work
