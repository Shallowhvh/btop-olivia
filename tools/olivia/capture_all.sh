#!/usr/bin/env bash
# Re-capture every README screenshot from the locally built binary (real output, no mock data).
# Usage: tools/olivia/capture_all.sh [outdir]
# The process list is restricted to root-owned system processes (see screenshot.sh) so the
# capturing user's account name, apps and home paths never appear in published images.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
out="${1:-$here/../../Img/olivia/screenshots}"
mkdir -p "$out"
export UPDATE_MS="${UPDATE_MS:-250}" WAIT="${WAIT:-45}"
"$here/workload.sh" 900 &
wl=$!
trap 'kill $wl 2>/dev/null || true' EXIT
for t in guts sour guts-spilled vampire deja-vu favorite-crime; do
  "$here/screenshot.sh" "$t" "$out/$t.png"
done
"$here/screenshot.sh" guts "$out/minimal.png" --minimal
KEYS=$'Type "S"\nSleep 1s' "$here/screenshot.sh" guts "$out/session.png"
KEYS=$'Escape\nSleep 1s' WAIT=4 "$here/screenshot.sh" guts "$out/menu.png"
KEYS=$'Type "o"\nSleep 1s' WAIT=4 "$here/screenshot.sh" guts "$out/options.png"
