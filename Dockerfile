# syntax=docker/dockerfile:1
#
# Fudge cross compilers for every architecture, built with crosstool-ng as in the
# Fudge Handbook (https://www.fudgeos.com/docs/). Each toolchain is its own stage, so
# BuildKit builds them in parallel and caches them separately. The final image
# has all of them in /opt/x-tools/<tuple>/bin, already on $PATH.
#
#   docker build -t fudge-toolchains .
#   docker run --rm -it -v "$PWD":/src -w /src fudge-toolchains
#
# Only some architectures:
#   docker build --target m68k-unknown-elf -t fudge-m68k .

ARG BASE=debian:trixie
ARG CTNG_VERSION=1.29.0

FROM ${BASE} AS ctng
ARG CTNG_VERSION
ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update

RUN apt-get install -y --no-install-recommends \
    autoconf \
    automake \
    bison bzip2 \
    ca-certificates \
    file \
    flex \
    g++ \
    gawk \
    gcc \
    gperf \
    help2man \
    libncurses-dev \
    libtool \
    libtool-bin \
    make \
    patch \
    pkgconf \
    python3-dev \
    rsync \
    texinfo \
    unzip \
    wget \
    xz-utils

RUN rm -rf /var/lib/apt/lists/*

RUN cd /tmp \
    && wget -q http://crosstool-ng.org/download/crosstool-ng/crosstool-ng-${CTNG_VERSION}.tar.bz2 \
    && tar xjf crosstool-ng-${CTNG_VERSION}.tar.bz2

RUN cd /tmp/crosstool-ng-${CTNG_VERSION} \
    && ./configure \
    && make \
    && make install

RUN cd / && rm -rf /tmp/crosstool-ng-*

RUN cat > /usr/local/bin/build-toolchain <<'EOF'
#!/bin/sh
set -e
mkdir -p /tmp/build
cd /tmp/build
printf '%s\n' "$@" \
    'CT_KERNEL_BARE_METAL=y' \
    'CT_PREFIX_DIR="/opt/x-tools/${CT_TARGET}"' \
    '# CT_LOG_PROGRESS_BAR is not set' > defconfig
ct-ng defconfig
echo "Building $(ct-ng show-tuple)"
ct-ng build || { tail -n 100 build.log; exit 1; }
cd /
rm -rf /tmp/build "$HOME/src"
EOF

RUN chmod +x /usr/local/bin/build-toolchain && useradd -m builder && mkdir /opt/x-tools && chown builder /opt/x-tools

USER builder

FROM ctng AS i386-unknown-elf
RUN build-toolchain CT_ARCH_X86=y CT_ARCH_32=y

FROM ctng AS x86_64-unknown-elf
RUN build-toolchain CT_ARCH_X86=y CT_ARCH_64=y

FROM ctng AS arm-unknown-eabi
RUN build-toolchain CT_ARCH_ARM=y

FROM ctng AS aarch64-unknown-elf
RUN build-toolchain CT_ARCH_ARM=y CT_ARCH_64=y

FROM ctng AS riscv32-unknown-elf
RUN build-toolchain CT_ARCH_RISCV=y CT_ARCH_32=y

FROM ctng AS riscv64-unknown-elf
RUN build-toolchain CT_ARCH_RISCV=y CT_ARCH_64=y

FROM ctng AS m68k-unknown-elf
RUN build-toolchain CT_ARCH_M68K=y

FROM ${BASE}
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates cpio git make && rm -rf /var/lib/apt/lists/*

COPY --from=i386-unknown-elf /opt/x-tools /opt/x-tools
COPY --from=x86_64-unknown-elf /opt/x-tools /opt/x-tools
COPY --from=arm-unknown-eabi /opt/x-tools /opt/x-tools
COPY --from=aarch64-unknown-elf /opt/x-tools /opt/x-tools
COPY --from=riscv32-unknown-elf /opt/x-tools /opt/x-tools
COPY --from=riscv64-unknown-elf /opt/x-tools /opt/x-tools
COPY --from=m68k-unknown-elf /opt/x-tools /opt/x-tools

ENV PATH=/opt/x-tools/i386-unknown-elf/bin:/opt/x-tools/x86_64-unknown-elf/bin:/opt/x-tools/arm-unknown-eabi/bin:/opt/x-tools/aarch64-unknown-elf/bin:/opt/x-tools/riscv32-unknown-elf/bin:/opt/x-tools/riscv64-unknown-elf/bin:/opt/x-tools/m68k-unknown-elf/bin:$PATH
