#!/usr/bin/env bash
# Builds the payload for a release and stamps the catalogue entry for it.
# Run by the release workflow once the next version is known.
#
# Usage: tools/build_release.sh <version>
set -euo pipefail

version="${1:?version, for example 0.3.1}"
cd "$(dirname "$0")/.."

make DAEMON_VERSION="$version"

mkdir -p build/release
bash tools/stamp_repo_manifest.sh ps5-discord-rpc.elf "$version" > build/release/repo.json
