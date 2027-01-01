#!/usr/bin/env bash
# Runs every test group, as many at a time as there are processor cores. Works on macOS, Linux and Windows (Git Bash).
#   tools/run-tests.sh <scratch folder> [folder for the recordings of version 2]
# The second folder (128 MB) is filled on the first run and then only read; without it the comparison with version 2 is skipped.
# The host test needs the plug-ins in the user's plug-in folders and is skipped if they are not there.
cd "$(dirname "$0")/.." || exit 1
if [ -z "$1" ]; then echo "usage: tools/run-tests.sh <scratch folder> [folder for the recordings of version 2]" >&2; exit 2; fi
mkdir -p "$1"; S="$(cd "$1" && pwd)"; V2=""; if [ -n "$2" ]; then mkdir -p "$2"; V2="$(cd "$2" && pwd)" || exit 2; fi
build="${BUILD_DIR:-build}"
jobs_max="${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || nproc 2>/dev/null || echo 4)}"

exe() { local f="$build/$1_artefacts/Release/$1"; if [ -f "$f.exe" ]; then f="$f.exe"; fi; echo "$f"; }
if [ -n "$V2" ] && [ ! -f "$V2/names.txt" ]; then "$(exe MenekseDumpV2)" "$V2" || exit 2; fi
names=(); pids=()
start() {                                   # start <log name> <program> [arguments]
    local name="$1" program; program="$(exe "$2")"; shift 2
    if [ ! -f "$program" ]; then echo "$program is missing: build first" >&2; exit 2; fi
    while [ "$(jobs -rp | wc -l)" -ge "$jobs_max" ]; do sleep 0.1; done
    "$program" "$@" > "$S/$name.log" 2>&1 &
    pids+=($!); names+=("$name")
}

start hand MenekseUiTest "$S/hand"; wait "${pids[0]}"; hand=$?      # clicks and drags need an idle machine, so this one runs alone
start ui   MenekseTest "$S/ui" ui
start full MenekseTest "$S/full"
start audio MenekseAudioTest "$S/audio"
for g in voice seq arp random fx dist midi presets scope; do start "feat_$g" MenekseFeatureTest "$S/feat_$g" "$g"; done
if [ -n "$V2" ]; then start compat MenekseCompatTest "$V2"; else echo "compat: skipped (no folder for version 2 given)"; fi
if [ -f "$(exe MenekseHostTest)" ] && [ -d "$HOME/Library/Audio/Plug-Ins/VST3/Menekse.vst3" ] && [ -d "$HOME/Library/Audio/Plug-Ins/Components/Menekse.component" ]; then
    start host_vst3 MenekseHostTest "$HOME/Library/Audio/Plug-Ins/VST3/Menekse.vst3"
    start host_au   MenekseHostTest "AudioUnit:Synths/aumu,Mnks,Vhpl"
else
    echo "host: skipped (the plug-ins are not installed or the test is not built)"
fi

bad=0
for i in "${!pids[@]}"; do
    wait "${pids[$i]}"; code=$?; if [ "$i" -eq 0 ]; then code=$hand; fi
    last="$(grep -E "failures" "$S/${names[$i]}.log" | tail -1)"
    printf '%-14s exit %-4s %s\n' "${names[$i]}" "$code" "${last:-NO RESULT LINE}"
    if [ "$code" -ne 0 ] || [ -z "$last" ]; then bad=1; grep -E "FAIL|^     [A-Z].*->" "$S/${names[$i]}.log"; tail -5 "$S/${names[$i]}.log"; fi
done
exit $bad
