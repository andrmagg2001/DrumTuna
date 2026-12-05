#!/bin/bash
# Builds the macOS installer from the Release build (cmake --build --preset plugin-release).
#
#   packaging/build_pkg.sh                      unsigned package, for your own machines
#   packaging/build_pkg.sh --app-identity "Developer ID Application: Name (TEAMID)" \
#                          --installer-identity "Developer ID Installer: Name (TEAMID)" \
#                          [--notary-profile <keychain profile>]
#
# Distribution to other people needs the Apple Developer Program: both Developer ID certificates,
# and a notarytool keychain profile (xcrun notarytool store-credentials).
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
artefacts="$root/build/plugin-release/plugin/DrumTuna_artefacts/Release"
version=$(sed -n 's/^project(DrumTuna VERSION \([0-9.]*\).*/\1/p' "$root/CMakeLists.txt")
out="$root/build/package"
app_identity=""
installer_identity=""
notary_profile=""

while [ $# -gt 0 ]; do
    case "$1" in
        --app-identity) app_identity="$2"; shift 2 ;;
        --installer-identity) installer_identity="$2"; shift 2 ;;
        --notary-profile) notary_profile="$2"; shift 2 ;;
        *) echo "unknown option: $1" >&2; exit 2 ;;
    esac
done

for bundle in "VST3/DrumTuna.vst3" "AU/DrumTuna.component" "Standalone/DrumTuna.app"; do
    [ -d "$artefacts/$bundle" ] || { echo "missing $artefacts/$bundle: build the plugin-release preset first" >&2; exit 1; }
done

rm -rf "$out"
mkdir -p "$out/stage/vst3" "$out/stage/au" "$out/stage/app" "$out/components"
ditto --norsrc --noextattr --noqtn "$artefacts/VST3/DrumTuna.vst3" "$out/stage/vst3/DrumTuna.vst3"
ditto --norsrc --noextattr --noqtn "$artefacts/AU/DrumTuna.component" "$out/stage/au/DrumTuna.component"
ditto --norsrc --noextattr --noqtn "$artefacts/Standalone/DrumTuna.app" "$out/stage/app/DrumTuna.app"

if [ -n "$app_identity" ]; then
    for bundle in "$out/stage/vst3/DrumTuna.vst3" "$out/stage/au/DrumTuna.component"; do
        codesign --force --timestamp --options runtime --sign "$app_identity" "$bundle"
    done
    codesign --force --timestamp --options runtime --entitlements "$root/packaging/entitlements.plist" \
        --sign "$app_identity" "$out/stage/app/DrumTuna.app"
fi

# One component package per format. Bundles are not relocatable: always install where the hosts look.
component() {
    local name=$1 identifier=$2 location=$3
    COPYFILE_DISABLE=1 pkgbuild --analyze --root "$out/stage/$name" "$out/$name.plist" > /dev/null
    plutil -replace 0.BundleIsRelocatable -bool NO "$out/$name.plist"
    COPYFILE_DISABLE=1 pkgbuild --root "$out/stage/$name" --component-plist "$out/$name.plist" --identifier "$identifier" \
        --version "$version" --install-location "$location" "$out/components/$name.pkg" > /dev/null
}
component vst3 com.drumtuna.drumtuna.vst3 /Library/Audio/Plug-Ins/VST3
component au com.drumtuna.drumtuna.au /Library/Audio/Plug-Ins/Components
component app com.drumtuna.drumtuna.app /Applications

package="$out/DrumTuna-$version.pkg"
productbuild --distribution "$root/packaging/Distribution.xml" --resources "$root/packaging" \
    --package-path "$out/components" "$out/unsigned.pkg" > /dev/null

if [ -n "$installer_identity" ]; then
    productsign --sign "$installer_identity" "$out/unsigned.pkg" "$package" > /dev/null
    rm "$out/unsigned.pkg"
else
    mv "$out/unsigned.pkg" "$package"
fi

if [ -n "$notary_profile" ]; then
    xcrun notarytool submit "$package" --keychain-profile "$notary_profile" --wait
    xcrun stapler staple "$package"
    spctl -a -vv -t install "$package"
fi

echo "$package"
