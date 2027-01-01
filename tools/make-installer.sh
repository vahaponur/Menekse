#!/usr/bin/env bash
# Makes the installer that people double-click, from the folder that package.sh has filled.
#
#   make-installer.sh <folder made by package.sh> <instrument or effect> <file name> <display name> <version> <bundle ID> <output.pkg or output.exe>
#
# An instrument comes with its standalone app. An effect does not: on its own it has nothing to work on but the
# microphone, and it would ask for permission to use that. The app of an effect is in the .zip download.
# macOS (.pkg): installs for the current user only, in the same folders as the manual steps. No administrator password
# is needed, and an older copy is replaced instead of showing up twice. Files that come out of an installer do not carry
# the "downloaded from the internet" mark, so nobody needs Terminal.
# Windows (.exe): made with Inno Setup from installer.iss, which is next to this script.
# Neither is signed with a paid certificate. All plugins of Asynced Labs use the same script.
set -euo pipefail

[ $# -eq 7 ] || { sed -n 's/^#   //p' "$0" >&2; exit 1; }
from="$1" kind="$2" file="$3" title="$4" version="$5" id="$6" out="$7"
case "$kind" in instrument|effect) ;; *) echo "Neither an instrument nor an effect: $kind" >&2; exit 1 ;; esac

if [ "${out##*.}" = exe ]; then
    iscc="/c/Program Files (x86)/Inno Setup 6/ISCC.exe"
    [ -f "$iscc" ] || { echo "Inno Setup 6 is missing: $iscc" >&2; exit 1; }
    export PLUGIN_FROM="$(cygpath -wa "$from")" PLUGIN_FILE="$file" PLUGIN_TITLE="$title" PLUGIN_VERSION="$version" PLUGIN_ID="$id" PLUGIN_KIND="$kind"
    export PLUGIN_OUT_DIR="$(cygpath -wa "$(dirname "$out")")" PLUGIN_OUT_NAME="$(basename "$out" .exe)"
    "$iscc" -Qp "$(cygpath -wa "$(dirname "$0")/installer.iss")"
    exit
fi

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/packages" "$work/resources"

# part <name> <folder below the home folder> <what to copy>...
part() {
    local name="$1" to="$2"; shift 2
    local root="$work/$name"
    mkdir -p "$root"
    for item in "$@"; do ditto --norsrc --noextattr "$from/$item" "$root/$item"; done
    local options=(--root "$root" --identifier "$id.installer.$name" --version "$version" --install-location "$to")
    if [ "$name" != licenses ]; then
        # Always install in the folder above and over whatever version is there. Without this, macOS would look for
        # another copy of the bundle anywhere on the disk and update that one.
        cat > "$work/$name.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><array><dict>
    <key>RootRelativeBundlePath</key><string>$1</string>
    <key>BundleIsRelocatable</key><false/>
    <key>BundleIsVersionChecked</key><false/>
    <key>BundleHasStrictIdentifier</key><false/>
    <key>BundleOverwriteAction</key><string>upgrade</string>
</dict></array></plist>
PLIST
        options+=(--component-plist "$work/$name.plist")
    fi
    pkgbuild --quiet "${options[@]}" "$work/packages/$name.pkg"
}

part vst3       "/Library/Audio/Plug-Ins/VST3"                            "$file.vst3"
part component  "/Library/Audio/Plug-Ins/Components"                      "$file.component"
[ "$kind" = effect ] ||
part app        "/Applications"                                          "$file.app"
part licenses   "/Library/Application Support/Asynced Labs/Licenses/$file" LICENSE.txt licenses BUILD-INFO.txt

also="" open="" line="" choice="" ref=""
if [ "$kind" = instrument ]; then
    also=" You also get $file as an app that opens without one."
    open="<p>No music program? Press Command-Space, type <b>$file</b> and press Return.</p>"
    line='<line choice="app"/>'
    choice="<choice id=\"app\" title=\"Standalone app\"><pkg-ref id=\"$id.installer.app\"/></choice>"
    ref="<pkg-ref id=\"$id.installer.app\" version=\"$version\">app.pkg</pkg-ref>"
fi

cat > "$work/resources/welcome.html" <<HTML
<!DOCTYPE html><html><head><meta charset="utf-8"><style>body{font:13px -apple-system,Helvetica,sans-serif}@media(prefers-color-scheme:dark){body{color:#fff}}</style></head><body>
<p><b>$title $version</b> by Asynced Labs. Free and open source.</p>
<p>Close your music program if it is open. Then click <b>Continue</b> and <b>Install</b>. Everything goes to the right place by itself.</p>
<p>It works in Ableton Live, FL Studio, Logic Pro, GarageBand, REAPER, Cubase and most other music programs.$also</p>
<p>If you already have an older version, it is replaced. Your own presets stay.</p></body></html>
HTML
cat > "$work/resources/conclusion.html" <<HTML
<!DOCTYPE html><html><head><meta charset="utf-8"><style>body{font:13px -apple-system,Helvetica,sans-serif}@media(prefers-color-scheme:dark){body{color:#fff}}</style></head><body>
<p><b>$title is installed.</b></p>
<p>Open your music program and look for <b>$file</b> in its list of plugins. If it is not there yet, scan for plugins in the settings of your music program.</p>
$open</body></html>
HTML

cat > "$work/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>$title $version</title>
    <welcome file="welcome.html" mime-type="text/html"/>
    <conclusion file="conclusion.html" mime-type="text/html"/>
    <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <domains enable_anywhere="false" enable_currentUserHome="true" enable_localSystem="false"/>
    <volume-check><allowed-os-versions><os-version min="11.0"/></allowed-os-versions></volume-check>
    <choices-outline><line choice="vst3"/><line choice="component"/>$line<line choice="licenses"/></choices-outline>
    <choice id="vst3" title="VST3 plugin"><pkg-ref id="$id.installer.vst3"/></choice>
    <choice id="component" title="Audio Unit"><pkg-ref id="$id.installer.component"/></choice>
    $choice
    <choice id="licenses" title="Licenses" visible="false"><pkg-ref id="$id.installer.licenses"/></choice>
    <pkg-ref id="$id.installer.vst3" version="$version">vst3.pkg</pkg-ref>
    <pkg-ref id="$id.installer.component" version="$version">component.pkg</pkg-ref>
    $ref
    <pkg-ref id="$id.installer.licenses" version="$version">licenses.pkg</pkg-ref>
</installer-gui-script>
XML
productbuild --quiet --distribution "$work/distribution.xml" --resources "$work/resources" --package-path "$work/packages" "$out"
