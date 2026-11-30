#!/usr/bin/env bash
# Builds ps5-discord-rpc.elf.
#
# Uses a local SDK when PS5_PAYLOAD_SDK is set, otherwise builds inside the
# Docker image described by the Dockerfile.
set -euo pipefail

cd "$(dirname "$0")"

if [[ -n "${PS5_PAYLOAD_SDK:-}" ]]; then
  make "$@"
else
  docker build --tag ps5-discord-rpc-build .
  docker run --rm --volume "$PWD:/src" ps5-discord-rpc-build make "$@"
fi

ls -l ps5-discord-rpc.elf
