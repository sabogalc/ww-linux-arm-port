# Build with --platform=linux/arm64.
# No game data is copied into this image.
FROM debian:bullseye

ARG DEBIAN_FRONTEND=noninteractive

# Use archived Bullseye repositories consistently. The original fallback only
# covered update failures, not a successful update followed by install failure.
# Package signatures remain enabled; only historical Release expiry is disabled.
RUN printf '%s\n' \
    'deb http://archive.debian.org/debian bullseye main' \
    'deb http://archive.debian.org/debian-security bullseye-security main' \
    > /etc/apt/sources.list \
    && rm -f /etc/apt/sources.list.d/* \
    && apt-get -o Acquire::Check-Valid-Until=false update \
    && apt-get install -y --no-install-recommends \
       ca-certificates \
       build-essential \
       binutils \
       cmake \
       ninja-build \
       pkg-config \
       python3 \
       python3-pip \
       libsdl2-dev \
       libgles2-mesa-dev \
       libegl1-mesa-dev \
       libzstd-dev \
    && rm -rf /var/lib/apt/lists/*

# Upstream Starlet needs CMake >= 3.21.
RUN python3 -m pip install --no-cache-dir cmake==3.31.6

ENV CC=gcc
ENV CXX=g++
ENV JOBS=2

WORKDIR /src

CMD ["bash", "tools/build.sh"]
