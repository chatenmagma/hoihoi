#!/usr/bin/env bash
# Behavior tests. Usage: ./run.sh [filter]
source "$(dirname "$0")/lib.sh"
pass=0; fail=0

report() { # name, reason
    if [[ -z $2 ]]; then pass=$((pass + 1)); printf 'ok    %s\n' "$1"
    else fail=$((fail + 1)); printf 'FAIL  %s: %s\n' "$1" "$2"; fi
}

for t in "$ROOT"/tests/*"${1:-}"*.hoi; do
    [[ -e $t ]] || continue
    run_hoi "$t"
    reason=$(crash_reason)
    if [[ -z $reason ]]; then
        got=$(canon < "$TMP/out"); want=$(canon < "${t%.hoi}.out")
        if (( CODE != 0 )); then reason="exit code $CODE"
        elif [[ $got != "$want" ]]; then
            reason="expected [$(paste -sd' ' <<< "$want")], got [$(head -5 <<< "$got" | paste -sd' ' -)]"
        fi
    fi
    report "$(basename "$t" .hoi)" "$reason"
done

# Invalid programs: they must fail cleanly with the right message
for t in "$ROOT"/errors/*"${1:-}"*.hoi; do
    [[ -e $t ]] || continue
    run_hoi "$t"
    reason=$(crash_reason)
    if [[ -z $reason ]]; then
        want=$(< "${t%.hoi}.err")
        if (( CODE == 0 )); then reason="accepted but it should be rejected"
        elif ! grep -qF -- "$want" "$TMP/err"; then reason="expected message: $want"
        fi
    fi
    report "errors/$(basename "$t" .hoi)" "$reason"
done

echo; echo "$pass passed, $fail failed"
(( fail == 0 ))
