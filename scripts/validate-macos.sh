#!/usr/bin/env bash
# Run both independent AU validators even if either reports an error.
set -uo pipefail
mkdir -p validation
bash scripts/validate-au-smoke.sh
smoke_status=$?
bash scripts/validate-au.sh
au_status=$?
printf 'AU in-process smoke exit: %s\nAU auval exit: %s\n' "$smoke_status" "$au_status" | tee validation/format-status.txt
(( smoke_status == 0 && au_status == 0 ))
