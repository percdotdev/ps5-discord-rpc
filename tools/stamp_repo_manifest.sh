#!/usr/bin/env bash
# Prints repo.json stamped with a release build's checksum and date.
# The version in repo.json is set by the release workflow (release-please).
#
# Usage: tools/stamp_repo_manifest.sh <path-to-elf> > stamped.json
set -euo pipefail

elf="${1:?path to elf}"
manifest="$(dirname "$0")/../repo.json"

checksum="$(sha256sum "$elf" | cut -d' ' -f1)"
today="$(date -u +%Y-%m-%d)"

jq --arg checksum "$checksum" --arg today "$today" \
   '.payloads[0].checksum = $checksum
    | .payloads[0].last_update = $today' \
   "$manifest"
