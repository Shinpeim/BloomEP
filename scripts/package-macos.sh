#!/bin/bash
set -euo pipefail

# The input directory contains the JUCE Release artefacts.
source_dir=${1:?Specify the JUCE Release directory}
output=${2:?Specify an output pkg path}
version=${3:?Specify a build number}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
plugins="$work/root/Library/Audio/Plug-Ins"
mkdir -p "$plugins"/{Components,VST3}
ditto "$source_dir/AU/Bloom EP.component" "$plugins/Components/Bloom EP.component"
ditto "$source_dir/VST3/Bloom EP.vst3" "$plugins/VST3/Bloom EP.vst3"

for bundle in "$plugins"/*/*; do
    if [[ -n ${TEAM_ID:-} ]]; then
        codesign --force --timestamp --options runtime --sign "Developer ID Application: $SIGNER ($TEAM_ID)" "$bundle"
    else
        codesign --force --sign - "$bundle"
    fi
    codesign --verify --strict --deep "$bundle"
done

# Always upgrade in the system plug-in folders, even if another copy exists.
pkgbuild --analyze --root "$work/root" "$work/components.plist"
for i in 0 1; do
    plutil -replace "$i.BundleIsRelocatable" -bool NO "$work/components.plist"
    plutil -replace "$i.BundleOverwriteAction" -string upgrade "$work/components.plist"
done
args=()
if [[ -n ${TEAM_ID:-} ]]; then
    args=(--sign "Developer ID Installer: $SIGNER ($TEAM_ID)" --timestamp)
fi
pkgbuild --root "$work/root" --component-plist "$work/components.plist" \
    --identifier audio.bloomlab.bloomep.plugins --version "$version" \
    --install-location / "${args[@]}" "$output"

pkgutil --expand-full "$output" "$work/check"
for path in "Components/Bloom EP.component" "VST3/Bloom EP.vst3"; do
    bundle="$work/check/Payload/Library/Audio/Plug-Ins/$path"
    codesign --verify --strict --deep "$bundle"
    lipo "$bundle/Contents/MacOS/Bloom EP" -verify_arch arm64 x86_64
done
