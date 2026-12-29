#!/usr/bin/env bash
# Run both independent format validators even if either reports an error.
set -uo pipefail
bash scripts/validate-vst3-macos.sh
vst_status=$?
bash scripts/validate-au.sh
au_status=$?
printf 'VST3 pluginval exit: %s\nAU auval exit: %s\n' "$vst_status" "$au_status" | tee validation/format-status.txt
(( vst_status == 0 && au_status == 0 ))
