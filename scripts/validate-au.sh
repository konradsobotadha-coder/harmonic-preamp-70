#!/usr/bin/env bash
set -euo pipefail
au="$(cat validation/au-bundle-path.txt)"
plist="$au/Contents/Info.plist"
/usr/bin/plutil -p "$plist" | tee validation/au-info-plist.txt
# Check the registered component identity rather than guessing it from the filename.
type="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:type' "$plist")"
subtype="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:subtype' "$plist")"
manufacturer="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:manufacturer' "$plist")"
printf 'Expected component: %s %s %s\n' "$type" "$subtype" "$manufacturer"
[[ "$type" == aufx && "$subtype" == Ebln && "$manufacturer" == Embr ]]
userdir="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$userdir"
/usr/bin/ditto "$au" "$userdir/Harmonic Preamp 70.component"
registered() {
  # -al enumerates Audio Units and their locations, triggering a rescan.
  /usr/bin/arch -arm64 /usr/bin/auval -al > validation/registered-au.txt 2>&1 || true
  grep -E "^${type}[[:space:]]+${subtype}[[:space:]]+${manufacturer}([[:space:]]|$)" validation/registered-au.txt
}
refresh() { killall -9 AudioComponentRegistrar 2>/dev/null || true; sleep 3; }
refresh
if ! registered; then
  sleep 3
  if ! registered; then
    # Some ephemeral macOS CI accounts do not scan per-user Components folders.
    # Install into the usual system Components location only on this CI machine.
    if sudo -n true 2>/dev/null; then
      sysdir=/Library/Audio/Plug-Ins/Components
      sudo -n mkdir -p "$sysdir"
      sudo -n /usr/bin/ditto "$au" "$sysdir/Harmonic Preamp 70.component"
      rm -rf "$userdir/Harmonic Preamp 70.component"
      refresh
      registered || { sleep 5; registered || true; }
    fi
  fi
fi
cat validation/registered-au.txt
/usr/bin/arch -arm64 /usr/bin/auval -v "$type" "$subtype" "$manufacturer" 2>&1 | tee validation/auval.log
