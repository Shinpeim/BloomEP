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
cp packaging/README.txt "$stage/"
bash scripts/package-source.sh "$stage"
ditto -c -k --keepParent --norsrc "$stage" BloomEP-macOS.zip

# Verify the shipped files after extraction.
ditto -x -k BloomEP-macOS.zip "$work/check"
cd "$work/check/BloomEP"
test -s README.txt
for file in LICENSE DISTRIBUTION.txt Licenses/* BloomEP-source.tar.gz JUCE-source.tar.gz; do
    test -s "$file"
    cmp "$stage/$file" "$file"
done
diff -r "$stage/Licenses" Licenses
tar -xOf BloomEP-source.tar.gz BloomEP-source/Plugin.cpp | cmp - "$OLDPWD/Plugin.cpp"
tar -xOf JUCE-source.tar.gz JUCE/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt | cmp - Licenses/VST3.txt
grep -q 'VST 3.8.0' "Bloom EP.vst3/Contents/Resources/moduleinfo.json"
for bundle in "Bloom EP.component" "Bloom EP.vst3"; do
    codesign --verify --strict --deep "$bundle"
    lipo "$bundle/Contents/MacOS/Bloom EP" -verify_arch arm64 x86_64
done
