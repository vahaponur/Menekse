#!/usr/bin/env bash
# Runs the finished installer the way a person would, minus the clicks, and checks what ends up on the computer.
#
#   check-installer.sh <installer.pkg or installer.exe> <folder made by package.sh> <instrument or effect> <file name>
#
# Only for the machines of GitHub Actions: it replaces an installed copy of the plugin.
set -euo pipefail

[ $# -eq 4 ] || { sed -n 's/^#   //p' "$0" >&2; exit 1; }
[ "${GITHUB_ACTIONS:-}" = true ] || { echo "This replaces installed plugins, so it only runs on GitHub Actions" >&2; exit 1; }
installer="$1" from="$2" kind="$3" file="$4"
same() { diff -r "$1" "$2" && echo "installed: $2"; }

if [ "${installer##*.}" = pkg ]; then
    plugins="$HOME/Library/Audio/Plug-Ins"
    # as if a browser had downloaded it
    xattr -w com.apple.quarantine "0083;$(printf %x "$(date +%s)");Safari;" "$installer"
    installer -pkg "$installer" -target CurrentUserHomeDirectory
    xattr -d com.apple.quarantine "$installer"
    installed=("$file.vst3:$plugins/VST3" "$file.component:$plugins/Components")
    if [ "$kind" = instrument ]; then installed+=("$file.app:$HOME/Applications"); else [ ! -e "$HOME/Applications/$file.app" ]; fi
    for pair in "${installed[@]}"; do
        name="${pair%%:*}"; target="${pair#*:}/$name"
        same "$from/$name" "$target"
        codesign --verify --deep --strict "$target"
        if xattr -r "$target" | grep quarantine; then echo "$target would be blocked by macOS" >&2; exit 1; fi
    done
    same "$from/LICENSE.txt" "$HOME/Library/Application Support/Asynced Labs/Licenses/$file/LICENSE.txt"
else
    export MSYS_NO_PATHCONV=1   # keep the /OPTIONS below as they are
    # a false alarm here would scare people away, so nothing with one gets published
    "/c/Program Files/Windows Defender/MpCmdRun.exe" -Scan -ScanType 3 -File "$(cygpath -wa "$installer")" -DisableRemediation
    vst3="/c/Program Files/Common Files/VST3/$file.vst3"; app="/c/Program Files/Asynced Labs/$file"
    menu="/c/ProgramData/Microsoft/Windows/Start Menu/Programs/$file.lnk"
    mkdir -p "$vst3"; echo old > "$vst3/left-over-from-an-older-version.txt"
    "$installer" /VERYSILENT /SUPPRESSMSGBOXES /NORESTART
    same "$from/$file.vst3" "$vst3"
    if [ "$kind" = instrument ]; then same "$from/$file.exe" "$app/$file.exe"; ls "$menu"; else [ ! -e "$app/$file.exe" ] && [ ! -e "$menu" ]; fi
    same "$from/LICENSE.txt" "$app/LICENSE.txt"
    "$app/unins000.exe" /VERYSILENT /SUPPRESSMSGBOXES /NORESTART
    for _ in $(seq 30); do [ -e "$vst3" ] || [ -e "$app" ] || break; sleep 1; done   # it finishes in the background
    if [ -e "$vst3" ] || [ -e "$app" ]; then echo "The uninstaller left files behind" >&2; exit 1; fi
    echo "uninstalled: nothing left"
fi
