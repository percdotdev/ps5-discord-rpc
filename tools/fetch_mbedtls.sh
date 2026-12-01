#!/usr/bin/env bash
# Downloads a pinned Mbed TLS release and verifies its checksum.
#
# Usage: tools/fetch_mbedtls.sh <version> <sha256> <destination-directory>
set -euo pipefail

version="${1:?version}"
sha256="${2:?sha256}"
destination="${3:?destination directory}"

archive="mbedtls-${version}.tar.bz2"
url="https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-${version}/${archive}"

mkdir -p "$destination"
cd "$destination"

curl --fail --location --silent --show-error --retry 5 --retry-all-errors --retry-delay 3 --output "$archive" "$url"
echo "${sha256}  ${archive}" | sha256sum --check --quiet

# Only the library sources and headers are needed.
tar -xjf "$archive" "mbedtls-${version}/library" "mbedtls-${version}/include" \
    "mbedtls-${version}/LICENSE"
rm "$archive"
