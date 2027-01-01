#!/bin/bash
# Run from the clean checkout used for the release build.
set -euo pipefail
dest=${1:?destination required}
juce=$(sed -n 's/^JUCE_SOURCE_DIR:STATIC=//p' build/CMakeCache.txt)
test -d "$juce/.git"
test "$(git -C "$juce" rev-parse HEAD)" = e929d107f59a7d14d826236bbe66fcc4ee46fdc8
for repo in . "$juce"; do
    git -C "$repo" diff --quiet HEAD -- || { echo "Modified sources in $repo" >&2; exit 1; }
done
sdk=juce_audio_processors_headless/format_types/VST3_SDK
grep -q 'MIT License' "$juce/modules/$sdk/LICENSE.txt"
grep -q 'VST 3.8.0' "$juce/modules/$sdk/pluginterfaces/vst/vsttypes.h"

cp LICENSE packaging/DISTRIBUTION.txt "$dest/"
printf '\nBloom EP %s\nJUCE %s\n' "$(git rev-parse HEAD)" "$(git -C "$juce" rev-parse HEAD)" >> "$dest/DISTRIBUTION.txt"
licenses="$dest/Licenses"
mkdir "$licenses"
cp packaging/AGPL-3.0.txt "$licenses/"
cp "$juce/LICENSE.md" "$licenses/JUCE.md"
copy_notice() {
    test -s "$juce/modules/$1"
    cp "$juce/modules/$1" "$licenses/$2.txt"
}
copy_notice "$sdk/LICENSE.txt" VST3
copy_notice juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt AudioUnitSDK
copy_notice 'juce_audio_plugin_client/AU/AudioUnitSDK/JUCE CHANGES.txt' AudioUnitSDK-changes
copy_notice juce_graphics/fonts/harfbuzz/COPYING HarfBuzz
copy_notice juce_graphics/unicode/sheenbidi/LICENSE SheenBidi
copy_notice juce_graphics/unicode/sheenbidi/JUCE_CHANGES.txt SheenBidi-changes
copy_notice juce_graphics/image_formats/jpglib/README JPEG
copy_notice juce_graphics/image_formats/pnglib/LICENSE PNG
copy_notice juce_core/zip/zlib/LICENSE zlib
copy_notice juce_core/zip/zlib/JUCE_CHANGES.txt zlib-changes
copy_notice 'juce_audio_formats/codecs/flac/Flac Licence.txt' FLAC
copy_notice 'juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt' OggVorbis
copy_notice juce_audio_formats/codecs/oggvorbis/libvorbis-1.3.7/COPYING Vorbis

git archive --prefix=BloomEP-source/ --format=tar.gz HEAD > "$dest/BloomEP-source.tar.gz"
# Include the JUCE build tools and modules, omitting unrelated SDKs and demos.
git -C "$juce" archive --prefix=JUCE/ --format=tar.gz HEAD CMakeLists.txt LICENSE.md extras/Build modules \
    ':!modules/juce_audio_plugin_client/AAX/SDK' ':!modules/juce_audio_devices/native/asio' > "$dest/JUCE-source.tar.gz"
