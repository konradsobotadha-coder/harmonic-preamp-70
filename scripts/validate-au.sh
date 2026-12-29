#!/usr/bin/env bash
set -euo pipefail
au="$(cat validation/au-bundle-path.txt)"
mkdir -p "$HOME/Library/Audio/Plug-Ins/Components"
/usr/bin/ditto "$au" "$HOME/Library/Audio/Plug-Ins/Components/Harmonic Preamp 70.component"
killall AudioComponentRegistrar 2>/dev/null || true
/usr/bin/auval -v aufx Ebln Embr 2>&1 | tee validation/auval.log
