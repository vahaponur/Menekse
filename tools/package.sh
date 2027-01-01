#!/usr/bin/env bash
# Packs a finished Release build into the downloads: one archive, on macOS and Windows also an installer, and the
# SHA-256 checksum of each.
#
#   tools/package.sh <platform-label> [build-dir] [output-dir]
#   tools/package.sh macOS-universal build dist
#
# GitHub Actions runs exactly this script, so anyone can repeat the packaging locally.
set -euo pipefail

label="${1:?usage: tools/package.sh <platform-label> [build-dir] [output-dir]}"
build="${2:-build}"
out="${3:-dist}"
cd "$(dirname "$0")/.."

artefacts="$build/Menekse_artefacts/Release"
version="$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' "$build/CMakeCache.txt" | tr -d '\r')"
juce="$(sed -n 's/^MENEKSE_JUCE_DIR:PATH=//p' "$build/CMakeCache.txt" | tr -d '\r')"
[ -f "$juce/LICENSE.md" ] || juce="$build/_deps/juce-src"
if [ -z "$version" ] || [ ! -f "$juce/LICENSE.md" ]; then echo "No finished build in $build" >&2; exit 1; fi

name="Menekse-$version-$label"
stage="$out/$name"
if [ -e "$stage" ]; then echo "$stage already exists: move it away first" >&2; exit 1; fi
mkdir -p "$stage/licenses"

# ---- binaries + install notes
case "$label" in
    macOS-*)
        cp -R "$artefacts/VST3/Menekse.vst3" "$artefacts/AU/Menekse.component" "$artefacts/Standalone/Menekse.app" "$stage/"
        for bundle in "$stage"/Menekse.*; do
            xattr -cr "$bundle"
            codesign --force --deep --sign - "$bundle"   # ad-hoc: no Apple Developer ID
            codesign --verify --deep --strict "$bundle"
            # JUCE code that is visible from outside gets mixed up with the JUCE of a host or of another plug-in, and crashes
            if nm -gU "$bundle/Contents/MacOS/Menekse" | grep "4juce" >/dev/null; then echo "$bundle exports JUCE symbols" >&2; exit 1; fi
        done
        ;;
    Windows-*)
        cp -R "$artefacts/VST3/Menekse.vst3" "$artefacts/Standalone/Menekse.exe" "$stage/"
        for binary in "$stage/Menekse.exe" "$stage/Menekse.vst3/Contents/x86_64-win/Menekse.vst3"; do
            [ -f "$binary" ] || { echo "$binary is missing" >&2; exit 1; }
            # these come with Microsoft's redistributable, which many computers do not have
            if grep -aiE "(MSVCP|VCRUNTIME)[0-9]+(_[0-9])?\.dll" "$binary" >/dev/null; then echo "$binary needs the Visual C++ redistributable" >&2; exit 1; fi
        done
        ;;
    Linux-*)   cp -R "$artefacts/VST3/Menekse.vst3" "$artefacts/Standalone/Menekse" "$stage/" ;;
    *) echo "Unknown platform label: $label" >&2; exit 1 ;;
esac
cp "tools/install-notes/${label%%-*}.txt" "$stage/INSTALL.txt"

# ---- licences
cp LICENSE "$stage/LICENSE.txt"
modules="$juce/modules"
cp "$juce/LICENSE.md"                                                          "$stage/licenses/JUCE.md"
cp "$modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt" "$stage/licenses/VST3-SDK.txt"
cp "$modules/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt"             "$stage/licenses/AudioUnitSDK.txt"
cp "$modules/juce_graphics/fonts/harfbuzz/COPYING"                             "$stage/licenses/HarfBuzz.txt"
cp "$modules/juce_graphics/unicode/sheenbidi/LICENSE"                          "$stage/licenses/SheenBidi.txt"
cp "$modules/juce_graphics/image_formats/pnglib/LICENSE"                       "$stage/licenses/libpng.txt"
cp "$modules/juce_graphics/image_formats/jpglib/README"                        "$stage/licenses/jpeglib.txt"
cp "$modules/juce_core/zip/zlib/README"                                        "$stage/licenses/zlib.txt"
cp "$modules/juce_audio_formats/codecs/flac/Flac Licence.txt"                  "$stage/licenses/FLAC.txt"
cp "$modules/juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt"       "$stage/licenses/Ogg-Vorbis.txt"

# ---- where this build came from
compiler_file="$(ls "$build"/CMakeFiles/*/CMakeCXXCompiler.cmake | head -1)"
compiler="$(sed -n 's/^set(CMAKE_CXX_COMPILER_ID "\(.*\)").*/\1/p' "$compiler_file" | tr -d '\r') $(sed -n 's/^set(CMAKE_CXX_COMPILER_VERSION "\(.*\)").*/\1/p' "$compiler_file" | tr -d '\r')"
if [ -n "${GITHUB_SHA:-}" ]; then
    source="$GITHUB_SERVER_URL/$GITHUB_REPOSITORY/tree/$GITHUB_SHA"
    built_by="$GITHUB_SERVER_URL/$GITHUB_REPOSITORY/actions/runs/$GITHUB_RUN_ID"
else
    source="local working copy of https://github.com/vahaponur/Menekse"
    built_by="local build, not an official download"
fi
cat > "$stage/BUILD-INFO.txt" <<TXT
Menekse $version ($label)
Source:    $source
Built by:  $built_by
JUCE:      https://github.com/juce-framework/JUCE/tree/${JUCE_COMMIT:-8.0.15}
Compiler:  $compiler
TXT

# ---- the installer that people double-click
case "$label" in
    macOS-*)   installer="Menekse-$version-macOS-installer.pkg" ;;
    Windows-*) installer="Menekse-$version-Windows-installer.exe" ;;
    *)         installer="" ;;
esac
if [ -n "$installer" ]; then
    ./tools/make-installer.sh "$stage" instrument Menekse "Menekşe" "$version" com.asyncedlabs.menekse "$out/$installer"
fi

# ---- archive + checksums
cd "$out"
case "$label" in
    macOS-*)   archive="$name.zip";    ditto -c -k --norsrc --keepParent "$name" "$archive" ;;
    Windows-*) archive="$name.zip";    cmake -E tar cf "$archive" --format=zip "$name" ;;
    Linux-*)   archive="$name.tar.gz"; tar -czf "$archive" "$name" ;;
esac
cat "$name/BUILD-INFO.txt"
for file in "$archive" ${installer:+"$installer"}; do
    if command -v sha256sum >/dev/null; then sha256sum "$file"; else shasum -a 256 "$file"; fi | tee "$file.sha256"
done
