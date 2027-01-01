#!/bin/bash
set -euo pipefail

release=build/BloomEP_artefacts/Release
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
stage="$work/BloomEP"
mkdir "$stage"
ditto "$release/AU/Bloom EP.component" "$stage/Bloom EP.component"
ditto "$release/VST3/Bloom EP.vst3" "$stage/Bloom EP.vst3"
for bundle in "$stage"/*; do
    codesign --force --sign - "$bundle"
done
cp packaging/README.txt LICENSE "$stage/"
ditto -c -k --keepParent --norsrc "$stage" BloomEP-macOS.zip

# Verify the shipped files after extraction.
ditto -x -k BloomEP-macOS.zip "$work/check"
cd "$work/check/BloomEP"
test -s README.txt
test -s LICENSE
for bundle in "Bloom EP.component" "Bloom EP.vst3"; do
    codesign --verify --strict --deep "$bundle"
    lipo "$bundle/Contents/MacOS/Bloom EP" -verify_arch arm64 x86_64
done
