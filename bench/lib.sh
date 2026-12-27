# Shared functions (include with "source")
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
BIN=${BIN:-$ROOT/../build/hoihoi}
TIMEOUT=${TIMEOUT:-5}
ulimit -c 0

[[ -x $BIN ]] || { echo "Binary not found: $BIN (use BIN=/path/to/hoihoi)" >&2; exit 2; }

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

# Run a program: output in $TMP/out, errors in $TMP/err, exit code in $CODE
run_hoi() {
    timeout "$TIMEOUT" "$BIN" "$1" 2> >(head -c 1000000 > "$TMP/err") | head -c 100000 > "$TMP/out"
    CODE=${PIPESTATUS[0]}
    wait $! 2>/dev/null
}

# Describe an abnormal exit (empty if everything is fine)
crash_reason() {
    if   (( CODE == 124 )); then echo "TIMEOUT"
    elif (( CODE == 141 )); then echo "ENDLESS OUTPUT"
    elif (( CODE >= 128 && CODE < 255 )); then echo "CRASH (signal $((CODE - 128)))"
    fi
}

# A cluster is printed in random order: sort its elements (flat clusters only)
canon() {
    local line
    while IFS= read -r line || [[ -n $line ]]; do
        if [[ $line =~ ^-?\{(.*)\}$ ]]; then line=${BASH_REMATCH[1]}; fi
        if [[ $line == *", "* ]]; then
            line=$(sed 's/, /\n/g' <<< "$line" | LC_ALL=C sort | paste -sd, -)
        fi
        printf '%s\n' "$line"
    done
}
