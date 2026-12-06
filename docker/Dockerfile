# syntax=docker/dockerfile:1
#
# Development environment for the Fire Emblem 8U decompilation.
#
# The image builds natively on linux/arm64, so Apple Silicon Macs run it
# without emulation. The repository (and your legally obtained baserom.gba)
# are bind-mounted at /work at runtime; nothing project-specific is baked
# into the image. See docs/docker.md for usage.

# Pin the compiler before the first FROM so both stages can use it;
# each stage redeclares `ARG AGBCC_COMMIT` to make it visible inside.
# See https://github.com/pret/agbcc
ARG AGBCC_COMMIT=da598c1d918402c42c0c0d7128ba14567f3175e9

# ------------------------------------------------------------------------
# Stage 1: build agbcc (slow, ROM-independent, cached in the image)
# ------------------------------------------------------------------------
FROM ubuntu:24.04 AS agbcc-builder

ARG AGBCC_COMMIT

# agbcc's build.sh compiles the compiler with the host toolchain and itself
# requires arm-none-eabi-as / arm-none-eabi-ar on the PATH (see its
# build.sh), so the builder stage needs the cross binutils as well.
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        binutils-arm-none-eabi \
        ca-certificates \
        git \
    && rm -rf /var/lib/apt/lists/*

RUN git clone https://github.com/pret/agbcc.git /src/agbcc \
    && git -C /src/agbcc checkout "$AGBCC_COMMIT"

# agbcc's install.sh appends "tools/agbcc" to its argument, so installing
# into /opt produces /opt/tools/agbcc.
RUN cd /src/agbcc && ./build.sh && ./install.sh /opt

# ------------------------------------------------------------------------
# Stage 2: runtime image
# ------------------------------------------------------------------------
FROM ubuntu:24.04

ARG AGBCC_COMMIT
ENV AGBCC_COMMIT=${AGBCC_COMMIT}


# build-essential ......... host tools (bin2c, gbagfx, scaninc, ...)
# gcc/binutils-arm-none-eabi  arm-none-eabi-cpp/as/ld/objcopy/strip
# libpng-dev, pkg-config .. tools/gbagfx
# python3 + Pillow/numpy .. scripts/tsa_png.py, scripts/tsa_generator.py, ...
# iconv is provided by libc-bin, part of the base image (Makefile CP932 pipe)
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        gcc-arm-none-eabi \
        binutils-arm-none-eabi \
        ca-certificates \
        git \
        libpng-dev \
        pkg-config \
        python3 \
        python3-numpy \
        python3-pil \
    && rm -rf /var/lib/apt/lists/*

COPY --from=agbcc-builder /opt/tools/agbcc /opt/agbcc
COPY entrypoint.sh /usr/local/bin/fe8u-entrypoint
RUN chmod +x /usr/local/bin/fe8u-entrypoint

WORKDIR /work
ENTRYPOINT ["/usr/local/bin/fe8u-entrypoint"]
CMD ["vanilla"]