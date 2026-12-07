#!/usr/bin/env bash
# Light, bursty CPU workload used while capturing screenshots so the graphs show real activity.
# Usage: tools/olivia/workload.sh <seconds>
end=$(( $(date +%s) + ${1:-30} ))
while [ "$(date +%s)" -lt "$end" ]; do
  n=$(( RANDOM % 4 + 1 ))
  for _ in $(seq "$n"); do timeout 1.$(( RANDOM % 9 )) yes > /dev/null & done
  wait
  sleep 1.$(( RANDOM % 9 ))
done
