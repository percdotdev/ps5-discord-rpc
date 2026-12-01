#!/usr/bin/env bash
# Prints repo.json stamped with a release build's version, checksum and date.
# The copy in the repository is the template; releases carry the stamped one.
#
# Usage: tools/stamp_repo_manifest.sh <path-to-elf> <version> > stamped.json
set -euo pipefail

elf="${1:?path to elf}"
version="${2:?version}"
manifest="$(dirname "$0")/../repo.json"

checksum="$(sha256sum "$elf" | cut -d' ' -f1)"
today="$(date -u +%Y-%m-%d)"

jq --arg version "$version" --arg checksum "$checksum" --arg today "$today" \
   '.payloads[0].version = $version
    | .payloads[0].checksum = $checksum
    | .payloads[0].last_update = $today' \
   "$manifest"
