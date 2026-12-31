#!/usr/bin/env bash
set -euo pipefail
# Do not assume a particular multi-configuration generator's artefact hierarchy.
root="$PWD/build"
find_bundle() {
  find "$root" -type d -name "$1" -path '*/Release/*' -print -quit
}
vst="$(find_bundle 'Harmonic Preamp 70.vst3')"
au="$(find_bundle 'Harmonic Preamp 70.component')"
printf 'VST3 bundle: %s\nAU bundle: %s\n' "$vst" "$au"
if [[ ! -d "$vst" || ! -d "$au" ]]; then
  find "$root" -type d \( -name '*.vst3' -o -name '*.component' \) -print
  exit 1
fi
mkdir -p dist validation
for bundle in "$vst" "$au"; do
  # CFBundleExecutable is authoritative: product name and executable may differ.
  executable="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$bundle/Contents/Info.plist")"
  binary="$bundle/Contents/MacOS/$executable"
  test -f "$binary"
  echo "Checking $binary"
  archs="$(/usr/bin/lipo -archs "$binary")"
  echo "$archs" | tee -a validation/architectures.txt
  [[ "$archs" == arm64 ]]
  # Ad-hoc testing signature, not Developer ID or notarization.
  /usr/bin/codesign --force --sign - --timestamp=none "$bundle"
  /usr/bin/codesign --verify --deep --strict --verbose=2 "$bundle"
done
/usr/bin/ditto -c -k --sequesterRsrc --keepParent "$vst" dist/HP70-0.5.0-beta-macOS-AppleSilicon-VST3.zip
/usr/bin/ditto -c -k --sequesterRsrc --keepParent "$au" dist/HP70-0.5.0-beta-macOS-AppleSilicon-AU.zip
cp LICENSE README.md dist/
git archive --format=zip --prefix=harmonic-preamp-70/ HEAD > dist/HP70-corresponding-project-source.zip
printf '%s\n' "$au" > validation/au-bundle-path.txt
printf '%s\n' "$vst" > validation/vst3-bundle-path.txt
(cd dist && /usr/bin/shasum -a 256 ./*.zip > SHA256SUMS.txt)

