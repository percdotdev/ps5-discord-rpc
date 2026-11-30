# Reproducible build environment for ps5-discord-rpc.elf.
#
# The ps5-payload-dev SDK is installed from its official release archive on
# top of a pinned Ubuntu, because no public SDK container image is published.
FROM ubuntu:24.04

ARG SDK_VERSION=v0.50

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
        bzip2 ca-certificates clang-18 curl lld-18 llvm-18 make unzip \
 && rm -rf /var/lib/apt/lists/*

RUN curl --fail --location --silent --show-error --output /tmp/sdk.zip \
        "https://github.com/ps5-payload-dev/sdk/releases/download/${SDK_VERSION}/ps5-payload-sdk.zip" \
 && unzip -q /tmp/sdk.zip -d /opt \
 && rm /tmp/sdk.zip

ENV PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk

WORKDIR /src
CMD ["make"]
