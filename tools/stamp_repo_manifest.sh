#!/usr/bin/env bash
# Prints repo.json stamped with a release's version, date and checksum.
#
# Usage: tools/stamp_repo_manifest.sh <version> <path-to-elf> > stamped.json
set -euo pipefail

version="${1:?version}"
elf="${2:?path to elf}"
manifest="$(dirname "$0")/../repo.json"

checksum="$(sha256sum "$elf" | cut -d' ' -f1)"
today="$(date -u +%Y-%m-%d)"

jq --arg version "$version" --arg checksum "$checksum" --arg today "$today" \
   '.payloads[0].version = $version
    | .payloads[0].checksum = $checksum
    | .payloads[0].last_update = $today' \
   "$manifest"
