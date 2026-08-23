FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    git \
    nasm \
    xorriso \
    grub-pc-bin \
    grub-common \
    qemu-system-x86 \
    doxygen \
    graphviz \
    clang-format \
    clang-tidy \
    clangd \
    python3 \
    wget \
    xz-utils \
    bzip2 \
    flex \
    texinfo \
    gperf \
    libmpc-dev \
    libmpfr-dev \
    libgmp-dev \
    && rm -rf /var/lib/apt/lists/*

# Cross-compiler i686-elf (GCC 12)
ARG GCC_VERSION=12.2.0
ARG BINUTILS_VERSION=2.40

WORKDIR /tmp/cross
RUN wget -q https://ftp.gnu.org/gnu/binutils/binutils-${BINUTILS_VERSION}.tar.xz && \
    wget -q https://ftp.gnu.org/gnu/gcc/gcc-${GCC_VERSION}/gcc-${GCC_VERSION}.tar.xz && \
    tar xf binutils-${BINUTILS_VERSION}.tar.xz && \
    tar xf gcc-${GCC_VERSION}.tar.xz && \
    mkdir build-binutils build-gcc && \
    cd build-binutils && \
    ../binutils-${BINUTILS_VERSION}/configure --target=i386-elf --prefix=/opt/cross --disable-nls && \
    make -j$(nproc) && make install && \
    cd ../build-gcc && \
    ../gcc-${GCC_VERSION}/configure --target=i386-elf --prefix=/opt/cross --disable-nls \
        --enable-languages=c,c++ --without-headers && \
    make -j$(nproc) all-gcc all-target-libgcc && \
    make install-gcc install-target-libgcc && \
    cd / && rm -rf /tmp/cross

ENV PATH="/opt/cross/bin:${PATH}"
WORKDIR /workspace
