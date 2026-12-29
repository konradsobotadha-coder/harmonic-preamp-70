#!/usr/bin/env bash
set -euo pipefail
au="$(cat validation/au-bundle-path.txt)"
plist="$au/Contents/Info.plist"
/usr/bin/plutil -p "$plist" | tee validation/au-info-plist.txt
type="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:type' "$plist")"
subtype="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:subtype' "$plist")"
manufacturer="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:manufacturer' "$plist")"
printf 'Expected component: %s %s %s\n' "$type" "$subtype" "$manufacturer"
[[ "$type" == aufx && "$subtype" == Ebln && "$manufacturer" == Embr ]]
[[ "$(uname -m)" == arm64 ]]
# On disposable CI use the system Components folder if available, otherwise user scope.
# Do not kill the registrar or run the unbounded enumeration that stalled prior headless CI.
userdir="$HOME/Library/Audio/Plug-Ins/Components"
sysdir="/Library/Audio/Plug-Ins/Components"
if sudo -n true 2>/dev/null; then
  sudo -n mkdir -p "$sysdir"
  sudo -n /usr/bin/ditto "$au" "$sysdir/Harmonic Preamp 70.component"
  echo "Installed in system Components"
else
  mkdir -p "$userdir"
  /usr/bin/ditto "$au" "$userdir/Harmonic Preamp 70.component"
  echo "Installed in user Components"
fi
sleep 3
# Still require Apple's own validator to exit successfully. Timeout is not a pass.
python3 scripts/ci-timeout.py 60 /usr/bin/auval -v "$type" "$subtype" "$manufacturer" 2>&1 | tee validation/auval.log
