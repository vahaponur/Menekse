#!/usr/bin/env bash
# Follows INSTALL.txt with a packaged download: unpacks it, copies the plug-ins to the user's plug-in folders, then runs
# Apple's auval and, if it is given, the host test on what is installed.
#   tools/ci-install-check.sh <Menekse-...-macOS-universal.zip> [MenekseHostTest]
# Meant for the machines of GitHub Actions: it never touches plug-ins that are already there.
set -euo pipefail
zip="${1:?usage: tools/ci-install-check.sh <zip> [MenekseHostTest]}"; host="${2:-}"
vst3="$HOME/Library/Audio/Plug-Ins/VST3/Menekse.vst3"; component="$HOME/Library/Audio/Plug-Ins/Components/Menekse.component"
for f in "$vst3" "$component"; do if [ -e "$f" ]; then echo "$f is already installed: not replaced" >&2; exit 1; fi; done

unpacked="$(mktemp -d)"
ditto -x -k "$zip" "$unpacked"
mkdir -p "$(dirname "$vst3")" "$(dirname "$component")"
ditto "$unpacked"/*/Menekse.vst3 "$vst3"; ditto "$unpacked"/*/Menekse.component "$component"
codesign --verify --deep --strict "$vst3" "$component"
lipo -archs "$component/Contents/MacOS/Menekse"
killall -9 AudioComponentRegistrar 2>/dev/null || true
for attempt in 1 2 3 4 5 6; do # the registrar needs a moment to notice a new component
    if auval -a 2>/dev/null | grep "Mnks Vhpl" >/dev/null; then break; fi
    echo "waiting for the component to be registered ($attempt)"; sleep 3
done
auval -v aumu Mnks Vhpl
if [ -n "$host" ]; then # once with a small screen and once with a large one: the window has another size then
    for screen in 681 1100; do MENEKSE_SCREEN=$screen "$host" "$vst3"; MENEKSE_SCREEN=$screen "$host" "AudioUnit:Synths/aumu,Mnks,Vhpl"; done
fi
