#!/usr/bin/env bash
set -euo pipefail
mkdir -p validation
au="$(cat validation/au-bundle-path.txt)"
plist="$au/Contents/Info.plist"
/usr/bin/plutil -p "$plist" | tee validation/au-info-plist.txt
type="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:type' "$plist")"
subtype="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:subtype' "$plist")"
manufacturer="$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:manufacturer' "$plist")"
executable="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$plist")"
printf 'Expected component: %s %s %s\n' "$type" "$subtype" "$manufacturer"
[[ "$type" == aufx && "$subtype" == Ebln && "$manufacturer" == Embr ]]
[[ "$(uname -m)" == arm64 ]]

# Install in the official per-user Components directory, under the same
# identity that invokes the registrar and auval. On fresh CI machines this
# avoids sudo-owned bundles and a stale system-wide registrar cache.
uid="$(id -u)"
username="$(id -un)"
userdir="$HOME/Library/Audio/Plug-Ins/Components"
installed="$userdir/Harmonic Preamp 70.component"
mkdir -p "$userdir"
/usr/bin/ditto "$au" "$installed"
/usr/bin/touch "$userdir"
/usr/bin/plutil -lint "$installed/Contents/Info.plist"
/usr/bin/codesign --verify --deep --strict --verbose=2 "$installed"
[[ "$(/usr/bin/lipo -archs "$installed/Contents/MacOS/$executable")" == arm64 ]]
{
  printf 'AU installed at %s\nUser UID: %s, architecture: %s\n' "$installed" "$uid" "$(uname -m)"
  /usr/bin/stat -f 'Components directory modified: %Sm' "$userdir"
  /usr/bin/pgrep -l -u "$uid" AudioComponentRegistrar || true
} | tee validation/registrar-diagnostics.txt

# Only a successful exit AND Apple's explicit validation-success marker
# are accepted. Keep each attempt's complete log for troubleshooting.
missing_component() {
  grep -Eiq "didn.t find the component|Cannot get Component.s Name strings|Error from retrieving Component Version" "$1"
}
run_auval() {
  local name="$1"; shift
  local outfile="validation/auval-${name}.log" status=0
  python3 scripts/ci-timeout.py 90 "$@" -v "$type" "$subtype" "$manufacturer" 2>&1 | tee "$outfile" || status=$?
  printf '\n=== %s (exit %s) ===\n' "$name" "$status" >> validation/auval.log
  cat "$outfile" >> validation/auval.log
  if [[ "$status" == 0 ]] && grep -Fq 'AU VALIDATION SUCCEEDED' "$outfile"; then
    return 0
  fi
  return 1
}
: > validation/auval.log
sleep 5
if run_auval initial /usr/bin/arch -arm64 /usr/bin/auval; then exit 0; fi
# Do not mask an actual validation error or a timeout by trying other routes.
missing_component validation/auval-initial.log || exit 1

# Component discovery failed. Refresh only the current CI user's registrar,
# never a global machine service or security setting. Updating the official
# Components directory mtime prompts the registry to scan again. The
# optional LaunchServices notification is bounded, as is AU enumeration.
echo 'Discovery failed; requesting a per-user component rescan' | tee -a validation/registrar-diagnostics.txt
lsregister='/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister'
if [[ -x "$lsregister" ]]; then
  python3 scripts/ci-timeout.py 15 "$lsregister" -f "$installed" >> validation/registrar-diagnostics.txt 2>&1 || true
fi
/usr/bin/touch "$userdir"
/usr/bin/killall -TERM -u "$username" AudioComponentRegistrar >> validation/registrar-diagnostics.txt 2>&1 || true
sleep 6
python3 scripts/ci-timeout.py 20 /usr/bin/arch -arm64 /usr/bin/auval -al > validation/au-discovery.log 2>&1 || true
if run_auval refreshed /usr/bin/arch -arm64 /usr/bin/auval; then exit 0; fi
missing_component validation/auval-refreshed.log || exit 1

# Some CI shells are entered from a non-GUI bootstrap namespace. If the
# actual current user's GUI domain exists, run Apple's same unmodified
# validator there; never run it as root and never fake registration.
if /bin/launchctl print "gui/$uid" >/dev/null 2>&1; then
  echo 'Retry in current user GUI bootstrap' | tee -a validation/registrar-diagnostics.txt
  if run_auval gui-bootstrap /bin/launchctl asuser "$uid" /usr/bin/arch -arm64 /usr/bin/auval; then
    exit 0
  fi
else
  echo 'Current CI user has no GUI bootstrap domain' | tee -a validation/registrar-diagnostics.txt
fi
echo 'Apple auval did not validate the installed component; no release pass' >&2
exit 1
