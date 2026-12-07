#!/usr/bin/env bash
# Side-by-side resource benchmark: upstream btop vs btop-olivia, identical terminal size and interval.
# Usage: UPSTREAM_BIN=/path/to/btop OLIVIA_BIN=bin/btop-olivia tools/olivia/bench.sh <seconds> <outfile>
# Runs each variant in its own detached tmux session (only those sessions are touched).
set -euo pipefail
secs="${1:-120}"; out="${2:-/dev/null}"
root="${BENCH_DIR:-$(mktemp -d)}"; rm -rf "$root/cfg-*"; mkdir -p "$root"
mk() { # name confdir-name conf-file-name extra
  mkdir -p "$root/cfg-$1/$2"
  printf 'update_ms = 1000\nsave_config_on_exit = False\nadaptive_refresh = False\n%s\n' "$4" > "$root/cfg-$1/$2/$3"
}
mk up btop btop.conf ""
mk ol btop-olivia btop-olivia.conf 'color_theme = "guts"'
mk olmin btop-olivia btop-olivia.conf 'color_theme = "guts"
show_apple_silicon = False
minimal_mode = True'
cleanup() { for s in up ol olmin; do tmux kill-session -t "bench-$s" 2>/dev/null || true; done; }
cleanup
trap cleanup EXIT
start() { tmux new-session -d -s "bench-$1" -x 200 -y 50 "XDG_CONFIG_HOME=$root/cfg-$1 XDG_STATE_HOME=$root/state-$1 $2"; }
start up "${UPSTREAM_BIN:?set UPSTREAM_BIN to an unmodified upstream btop build}"
start ol "${OLIVIA_BIN:-bin/btop-olivia}"
start olmin "${OLIVIA_BIN:-bin/btop-olivia}"
sleep 3
sleep "$secs"
{
echo "Benchmark: ${secs}s, 200x50 tmux, update_ms=1000, $(sysctl -n machdep.cpu.brand_string), macOS $(sw_vers -productVersion), $(date '+%Y-%m-%d %H:%M')"
printf '%-34s %8s %10s %12s %8s\n' variant pid rss_MiB cpu_time cpu_avg
for v in up:"upstream btop 1.4.8" ol:"btop-olivia (default)" olmin:"btop-olivia (minimal, no AS rows)"; do
  s="${v%%:*}"; name="${v#*:}"; pp=$(tmux list-panes -t "bench-$s" -F '#{pane_pid}'); p=$(pgrep -P "$pp" || echo "$pp")
  read -r rss t comm <<<"$(ps -o rss=,time=,comm= -p "$p")"
  case "$comm" in *btop*) ;; *) echo "pid $p is $comm, not btop" >&2; exit 1;; esac
  m=${t%%:*}; sec=${t#*:}
  cpu=$(echo "($m*60+$sec)*100/($secs+3)" | bc -l)
  printf '%-34s %8s %10.1f %12s %7.2f%%\n' "$name" "$p" "$(echo "$rss/1024" | bc -l)" "$t" "$cpu"
done
} | tee "$out"
