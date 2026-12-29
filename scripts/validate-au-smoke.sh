#!/usr/bin/env bash
set -euo pipefail
au="$(cat validation/au-bundle-path.txt)"
plist="$au/Contents/Info.plist"
executable="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$plist")"
factory="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:factoryFunction' "$plist")"
scratch="$(mktemp -d)"
trap 'rm -rf "$scratch"' EXIT
xcrun clang++ -arch arm64 -std=c++17 -O2 -Wall -Wextra tests/AuSmokeTest.cpp \
  -framework AudioToolbox -framework CoreFoundation -o "$scratch/au-smoke"
python3 scripts/ci-timeout.py 40 "$scratch/au-smoke" "$au/Contents/MacOS/$executable" "$factory" 2>&1 | tee validation/au-smoke.log
