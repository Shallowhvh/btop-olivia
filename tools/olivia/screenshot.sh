#!/usr/bin/env bash
# Capture a real screenshot of btop-olivia running in a headless terminal (via vhs).
# Usage: tools/olivia/screenshot.sh <theme> <output.png> [extra args...]
# Environment: BIN (binary path), WAIT (seconds before capture, default 6), W/H (pixels), FONT (size)
# Privacy: the process list is filtered to root-owned system processes by default (PROC_FILTER;
# in btop a leading "!" switches the filter to regex mode, so "!^root$" keeps only user root),
# so no personal user name, home directory or app list ends up in published images.
set -euo pipefail
theme="$1"; out="$2"; shift 2
root="$(cd "$(dirname "$0")/../.." && pwd)"
bin="${BIN:-$root/bin/btop-olivia}"
work="$(mktemp -d)"
mkdir -p "$work/cfg/btop-olivia"
cat > "$work/cfg/btop-olivia/btop-olivia.conf" <<CONF
color_theme = "$theme"
update_ms = ${UPDATE_MS:-1000}
adaptive_refresh = False
save_config_on_exit = False
${EXTRA_CONF:-}
CONF
cat > "$work/shot.tape" <<TAPE
Output "$work/out.gif"
Set Shell bash
Set FontSize ${FONT:-14}
Set Width ${W:-1600}
Set Height ${H:-1000}
Set Padding 0
Set Margin 0
Set WindowBar ""
Hide
Type "export PS1='' XDG_CONFIG_HOME='$work/cfg' XDG_STATE_HOME='$work/state' && clear && '$bin' -f '${PROC_FILTER:-!^root\$}' $* ; exit"
Enter
Show
Sleep ${WAIT:-6}s
${KEYS:-}
Screenshot "$out"
Type "q"
TAPE
vhs "$work/shot.tape" >/dev/null 2>&1
rm -rf "$work"
echo "$out"
