#!/bin/bash
# Run from the repository root with Git Bash.
set -euo pipefail

root=$PWD
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
stage="$work/BloomEP"
mkdir "$stage"
cp -R "build/BloomEP_artefacts/Release/VST3/Bloom EP.vst3" "$stage/"
cp packaging/README-windows.txt "$stage/README.txt"
bash scripts/package-source.sh "$stage"

zip=BloomEP-Windows-x64-Experimental.zip
cd "$work"
cmake -E tar cf "$root/$zip" --format=zip BloomEP
mkdir check
cd check
cmake -E tar xf "$root/$zip"
diff -r "$stage" BloomEP
test -s "BloomEP/Bloom EP.vst3/Contents/x86_64-win/Bloom EP.vst3"
grep -q 'VST 3.8.0' "BloomEP/Bloom EP.vst3/Contents/Resources/moduleinfo.json"
cd "$root"
sha256sum "$zip" > "$zip.sha256"
