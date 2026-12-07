#!/usr/bin/env bash
# Record the README terminal demo GIF from the locally built binary with vhs (real output).
# Usage: tools/olivia/demo.sh [output.gif]
# Like screenshot.sh, the process list is limited to root-owned system processes for privacy.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
out="${1:-$root/Img/olivia/demo.gif}"
bin="${BIN:-$root/bin/btop-olivia}"
work="$(mktemp -d)"
mkdir -p "$work/cfg/btop-olivia"
cat > "$work/cfg/btop-olivia/btop-olivia.conf" <<CONF
color_theme = "guts"
update_ms = 500
adaptive_refresh = False
save_config_on_exit = False
CONF
cat > "$work/rc" <<RC
export PS1='\$ ' PATH='$(dirname "$bin")':"\$PATH" XDG_CONFIG_HOME='$work/cfg' XDG_STATE_HOME='$work/state'
btop-olivia() { command btop-olivia -f '!^root\$' "\$@"; }
RC
cat > "$work/demo.tape" <<TAPE
Output "$out"
Set Shell bash
Set FontSize 13
Set Width 1400
Set Height 860
Set Padding 0
Set Margin 0
Set WindowBar ""
Set Framerate 12
Set TypingSpeed 60ms
Hide
Type "source '$work/rc' && clear"
Enter
Sleep 300ms
Show
Type "btop-olivia --intro"
Enter
Sleep 9s
Type "S"
Sleep 4s
Escape
Sleep 1s
Type "M"
Sleep 3s
Type "M"
Sleep 2s
Type "q"
Sleep 300ms
TAPE
"$here/workload.sh" 40 &
wl=$!
trap 'kill $wl 2>/dev/null || true; rm -rf "$work"' EXIT
vhs "$work/demo.tape" >/dev/null 2>&1
echo "$out"
