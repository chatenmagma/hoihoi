#!/usr/bin/env bash
# Measure execution times. Usage: ./bench.sh [runs]
# Run on a Release build, without parser.set_debug_level(1).
TIMEOUT=${TIMEOUT:-60}
source "$(dirname "$0")/lib.sh"
RUNS=${1:-5}

printf '%-20s %10s %10s\n' program "min (ms)" "avg (ms)"
for f in "$ROOT"/perf/*.hoi; do
    min=; total=0; reason=
    for ((i = 0; i < RUNS; i++)); do
        start=$(date +%s%N)
        timeout "$TIMEOUT" "$BIN" "$f" > /dev/null 2>&1
        CODE=$?
        ms=$(( ($(date +%s%N) - start) / 1000000 ))
        reason=$(crash_reason)
        (( CODE != 0 )) && { reason=${reason:-"code $CODE"}; break; }
        total=$((total + ms))
        [[ -z $min ]] || (( ms < min )) && min=$ms
    done
    if [[ -n $reason ]]; then printf '%-20s %s\n' "$(basename "$f" .hoi)" "$reason"
    else printf '%-20s %10d %10d\n' "$(basename "$f" .hoi)" "$min" $((total / RUNS)); fi
done
