#!/usr/bin/env bash
# Regenerates icons.json from assets/icon0.png and points repo.json at it.
#
# PS5 Payload Manager shows a payload's icon by looking up the entry's
# "icon_key" (the SHA-256 of the image) in the file named by "icons_url".
# Run this after changing the icon.
#
# Usage: tools/build_icons_manifest.sh
set -euo pipefail

cd "$(dirname "$0")/.."

icon="assets/icon0.png"
max_data_uri_chars=12288 # PS5 WebKit refuses longer data URIs

key="$(sha256sum "$icon" | cut -d' ' -f1)"
data_uri="data:image/png;base64,$(base64 -w0 "$icon")"

if (( ${#data_uri} > max_data_uri_chars )); then
  echo "error: $icon is too large (${#data_uri} > $max_data_uri_chars characters)" >&2
  exit 1
fi

printf '{\n  "icons": {\n    "%s": "%s"\n  }\n}\n' "$key" "$data_uri" > icons.json
sed -i "s/\"icon_key\": \"[^\"]*\"/\"icon_key\": \"$key\"/" repo.json

echo "wrote icons.json (${#data_uri} characters), icon_key $key"
