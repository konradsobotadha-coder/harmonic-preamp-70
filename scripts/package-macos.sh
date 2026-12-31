#!/usr/bin/env bash
set -euo pipefail
# Do not assume a particular multi-configuration generator's artefact hierarchy.
root="$PWD/build"
find_bundle() {
  find "$root" -type d -name "$1" -path '*/Release/*' -print -quit
}
au="$(find_bundle 'Harmonic Preamp 70.component')"
printf 'AU bundle: %s\n' "$au"
if [[ ! -d "$au" ]]; then
  find "$root" -type d -name '*.component' -print
  exit 1
fi
mkdir -p dist validation
# Remove obsolete generated macOS VST3 files, if reusing the build directory.
rm -f dist/HP70-0.5.0-beta-macOS-AppleSilicon-VST3.zip validation/vst3-bundle-path.txt
for bundle in "$au"; do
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
# The downloadable AU archive contains the intact signed bundle and tester docs.
cp LICENSE README.md docs/BETA_TEST.md docs/BETA_TEST_PL.md dist/
stage="$(mktemp -d)"
trap 'rm -rf "$stage"' EXIT
/usr/bin/ditto "$au" "$stage/Harmonic Preamp 70.component"
cp LICENSE README.md docs/BETA_TEST.md docs/BETA_TEST_PL.md "$stage/"
/usr/bin/ditto -c -k --sequesterRsrc "$stage" dist/HP70-0.5.0-beta-macOS-AppleSilicon-AU.zip
git archive --format=zip --prefix=harmonic-preamp-70/ HEAD > dist/HP70-corresponding-project-source.zip
printf '%s\n' "$au" > validation/au-bundle-path.txt
(cd dist && /usr/bin/shasum -a 256 ./*.zip > SHA256SUMS.txt)

