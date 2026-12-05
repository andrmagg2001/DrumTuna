#!/bin/bash
# Builds the macOS installer from the Release build (cmake --build --preset plugin-release).
#
#   packaging/build_pkg.sh                      unsigned package, for your own machines
#   packaging/build_pkg.sh --app-identity "Developer ID Application: Name (TEAMID)" \
#                          --installer-identity "Developer ID Installer: Name (TEAMID)" \
#                          [--notary-profile <keychain profile>]
#
# Distribution to other people needs the Apple Developer Program: both Developer ID certificates,
# and a notarytool keychain profile (xcrun notarytool store-credentials). DRUMTUNA_NOTARY_KEYCHAIN,
# if set, is the keychain that holds that profile (the release workflow uses a temporary one).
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

# Installer resources: the welcome text, and the licence followed by the notices of every
# third-party library compiled into the plugin. Whoever receives the binaries must receive both.
juce_modules="$(sed -n 's/^FETCHCONTENT_BASE_DIR:[A-Z]*=//p' "$root/build/plugin-release/CMakeCache.txt")/juce-src/modules"
rule=$(printf '=%.0s' {1..78})
notice() {
    local name=$1 licence=$2 file=$3
    [ -f "$file" ] || { echo "missing licence file for $name: $file (update the list in build_pkg.sh)" >&2; exit 1; }
    printf '\n\n%s\n%s (%s)\n%s\n\n' "$rule" "$name" "$licence" "$rule"
    cat "$file"
}
mkdir -p "$out/resources"
cp "$root/packaging/welcome.txt" "$out/resources/"
{
    cat <<'EOF'
DrumTuna is free software: you can redistribute it and/or modify it under the terms of the
GNU Affero General Public License as published by the Free Software Foundation, either
version 3 of the License, or (at your option) any later version. It is distributed in the
hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

Source code: https://github.com/andrmagg2001/DrumTuna

The full licence follows, then the notices of the third-party software inside DrumTuna.

EOF
    cat "$root/LICENSE"
    printf '\n\n%s\nTHIRD-PARTY SOFTWARE\n%s\n\n' "$rule" "$rule"
    cat <<'EOF'
JUCE (Copyright (c) Raw Material Software Limited) and its JavaScript bridge
@juce-framework/webview are used under the GNU Affero General Public License v3, printed above.
The other components keep their own licences, reproduced below.
EOF
    notice "pocketfft" "BSD-3-Clause" "$root/engine/third_party/pocketfft/LICENSE.md"
    notice "Archivo typeface, by Omnibus-Type" "SIL Open Font License 1.1" "$root/ui/src/fonts/OFL.txt"
    notice "VST3 SDK, by Steinberg Media Technologies" "MIT" "$juce_modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt"
    notice "AudioUnitSDK, by Apple" "Apache-2.0" "$juce_modules/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt"
    notice "zlib" "Zlib" "$juce_modules/juce_core/zip/zlib/LICENSE"
    notice "HarfBuzz" "MIT" "$juce_modules/juce_graphics/fonts/harfbuzz/COPYING"
    notice "SheenBidi" "Apache-2.0" "$juce_modules/juce_graphics/unicode/sheenbidi/LICENSE"
    notice "LunaSVG" "MIT" "$juce_modules/juce_graphics/drawables/lunasvg/LICENSE"
    notice "PlutoVG" "MIT" "$juce_modules/juce_graphics/drawables/lunasvg/plutovg/LICENSE"
    notice "libpng" "libpng-2.0" "$juce_modules/juce_graphics/image_formats/pnglib/LICENSE"
    notice "JPEG library, by the Independent JPEG Group" "IJG" "$juce_modules/juce_graphics/image_formats/jpglib/README"
    notice "libwebp" "BSD-3-Clause" "$juce_modules/juce_graphics/image_formats/libwebp/COPYING"
    notice "FLAC" "BSD-3-Clause" "$juce_modules/juce_audio_formats/codecs/flac/Flac Licence.txt"
    notice "libogg" "BSD-3-Clause" "$juce_modules/juce_audio_formats/codecs/ogg/COPYING"
    notice "libvorbis" "BSD-3-Clause" "$juce_modules/juce_audio_formats/codecs/vorbis/COPYING"
    notice "Opus" "BSD-3-Clause" "$juce_modules/juce_audio_formats/codecs/opus/opus/COPYING"
    notice "opusfile" "BSD-3-Clause" "$juce_modules/juce_audio_formats/codecs/opus/opusfile/COPYING"
    notice "libopusenc" "BSD-3-Clause" "$juce_modules/juce_audio_formats/codecs/opus/libopusenc/COPYING"
} > "$out/resources/license.txt"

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
productbuild --distribution "$root/packaging/Distribution.xml" --resources "$out/resources" \
    --package-path "$out/components" "$out/unsigned.pkg" > /dev/null

if [ -n "$installer_identity" ]; then
    productsign --sign "$installer_identity" "$out/unsigned.pkg" "$package" > /dev/null
    rm "$out/unsigned.pkg"
else
    mv "$out/unsigned.pkg" "$package"
fi

if [ -n "$notary_profile" ]; then
    notary=(--keychain-profile "$notary_profile")
    if [ -n "${DRUMTUNA_NOTARY_KEYCHAIN:-}" ]; then
        notary+=(--keychain "$DRUMTUNA_NOTARY_KEYCHAIN")
    fi
    xcrun notarytool submit "$package" "${notary[@]}" --wait
    xcrun stapler staple "$package"
    spctl -a -vv -t install "$package"
fi

echo "$package"
