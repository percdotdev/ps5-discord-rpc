#!/usr/bin/env bash
# Commits the stamped repo.json of a release back to main, so the copy in the
# repository matches the release. Run by the release workflow after publishing.
#
# Usage: tools/commit_repo_manifest.sh <version>
set -euo pipefail

version="${1:?version, for example 0.3.1}"
cd "$(dirname "$0")/.."

cp build/release/repo.json repo.json
if git diff --quiet -- repo.json; then
  exit 0
fi

git config user.name "github-actions[bot]"
git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
git commit -m "chore: record v$version in repo.json [skip ci]" -- repo.json
git pull --rebase origin main
git push origin HEAD:main
