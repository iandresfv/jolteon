FROM ubuntu:26.04

ARG USER_UID=1000
ARG USER_GID=1000

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install --yes --no-install-recommends \
        ca-certificates \
        ccache \
        clang \
        clang-format \
        clang-tidy \
        cmake \
        curl \
        g++ \
        gcovr \
        gdb \
        git \
        libcli11-dev \
        libclang-rt-21-dev \
        libcurl4-openssl-dev \
        libgmock-dev \
        libgtest-dev \
        libzip-dev \
        make \
        ninja-build \
        nlohmann-json3-dev \
        python3 \
        python3-pip \
        python3-venv \
        valgrind \
    && rm -rf /var/lib/apt/lists/*

COPY reference-requirements.txt /opt/reference-requirements.txt
RUN python3 -m venv /opt/reference \
    && /opt/reference/bin/pip install --no-cache-dir --no-deps --require-hashes \
        --requirement /opt/reference-requirements.txt

RUN userdel --remove ubuntu 2>/dev/null || true \
    && (getent group "${USER_GID}" >/dev/null || groupadd --gid "${USER_GID}" dev) \
    && useradd --create-home --uid "${USER_UID}" --gid "${USER_GID}" --shell /bin/bash dev

USER dev
WORKDIR /work
