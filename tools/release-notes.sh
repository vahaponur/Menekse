#!/usr/bin/env bash
# Prints the text of a release: .github/release-notes.md plus this version's part of CHANGELOG.md.
#   tools/release-notes.sh [v3.0.0]
# Stops if the changelog has nothing about the version, or if a version tag is given that does not match CMakeLists.txt.
set -euo pipefail
cd "$(dirname "$0")/.."
version="$(sed -n 's/^project(Menekse VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)"
tag="${1:-}"
case "$tag" in
    v[0-9]*) if [ "$tag" != "v$version" ]; then echo "Tag $tag does not match version $version in CMakeLists.txt" >&2; exit 1; fi ;;
esac
changes="$(awk -v v="$version" '/^## /{on = ($2 == v)} on && !/^## /' CHANGELOG.md)"
if [ -z "$(tr -d '[:space:]' <<< "$changes")" ]; then echo "CHANGELOG.md has no entry for $version" >&2; exit 1; fi
sed "s/@VERSION@/$version/g" .github/release-notes.md
printf '\n## Yenilikler / Changes\n%s\n' "$changes"
if [ -n "${GITHUB_RUN_ID:-}" ]; then
    printf '\nBuilt from commit %s by [this workflow run](%s/%s/actions/runs/%s).\n' "$GITHUB_SHA" "$GITHUB_SERVER_URL" "$GITHUB_REPOSITORY" "$GITHUB_RUN_ID"
fi
