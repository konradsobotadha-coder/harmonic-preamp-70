#!/usr/bin/env bash
set -euo pipefail
mkdir -p validation
scratch="$(mktemp -d)"
trap 'rm -rf "$scratch"' EXIT
vst="$(cat validation/vst3-bundle-path.txt)"
# Pin the same official release as the Windows gate.
curl --fail --location --retry 3 --silent --show-error \
  https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_macOS.zip \
  -o "$scratch/pluginval.zip"
/usr/bin/ditto -x -k "$scratch/pluginval.zip" "$scratch/unpacked"
validator="$(find "$scratch/unpacked" -type f -path '*/Contents/MacOS/pluginval' -print -quit)"
test -n "$validator"
archs="$(/usr/bin/lipo -archs "$validator")"
echo "pluginval architectures: $archs"
[[ " $archs " == *" arm64 "* ]]
/usr/bin/arch -arm64 "$validator" --strictness-level 5 --output-dir "$PWD/validation" --validate "$vst" 2>&1 | tee validation/pluginval-vst3.log
