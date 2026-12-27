#!/usr/bin/env bash
# Usage: ./fuzz.sh [sets|soup|all] [count] [seed]
#   sets: random + / - programs, compared with a model written in bash
#   soup: nearly valid random programs, looking for crashes and hangs
#   OPS="+" ./fuzz.sh sets   to test addition only
source "$(dirname "$0")/lib.sh"
MODE=${1:-all}; N=${2:-200}; SEED=${3:-$(date +%s)}
OPS=${OPS:-"+-"}
FAILDIR=$ROOT/failures
mkdir -p "$FAILDIR"
failures=0

save() { # name, reason
    failures=$((failures + 1))
    cp "$TMP/prog.hoi" "$FAILDIR/$1.hoi"
    (( failures <= 10 )) && echo "FAIL $1: $2"
}

# --- model: a cluster = one counter (positive or negative) per value 1..5 ---
declare -A M
VARS=(a b c)

rand_literal() { # result in LIT and LC[]
    local n=$((RANDOM % 4)) i v items=()
    LC=(0 0 0 0 0 0)
    for ((i = 0; i < n; i++)); do
        v=$((RANDOM % 5 + 1)); items+=("$v"); LC[v]=$((LC[v] + 1))
    done
    local IFS=,
    LIT="{${items[*]}}"
}

show() { # expected canonical output of a variable
    local v i c items=()
    for v in 1 2 3 4 5; do
        c=${M[$1$v]}
        for ((i = 0; i < c; i++)); do items+=("$v"); done
        for ((i = 0; i > c; i--)); do items+=("-|$v|"); done
    done
    if (( ${#items[@]} == 0 )); then echo ""
    else printf '%s\n' "${items[@]}" | LC_ALL=C sort | paste -sd, -; fi
}

fuzz_sets() {
    local it s v x y z op sign form expected
    for ((it = 0; it < N; it++)); do
        RANDOM=$((SEED + it))
        expected=()
        : > "$TMP/prog.hoi"
        for x in "${VARS[@]}"; do
            echo "$x = {};" >> "$TMP/prog.hoi"
            for v in 1 2 3 4 5; do M[$x$v]=0; done
        done
        for ((s = 0; s < 8; s++)); do
            x=${VARS[RANDOM % 3]}; y=${VARS[RANDOM % 3]}; z=${VARS[RANDOM % 3]}
            op=${OPS:RANDOM % ${#OPS}:1}
            [[ $op == + ]] && sign=1 || sign=-1
            form=$((RANDOM % 3))
            case $form in
                0) rand_literal; echo "$x = $LIT;" >> "$TMP/prog.hoi"
                   for v in 1 2 3 4 5; do M[$x$v]=${LC[v]}; done ;;
                1) echo "$x = $y $op $z;" >> "$TMP/prog.hoi"
                   local r=()
                   for v in 1 2 3 4 5; do r[v]=$((M[$y$v] + sign * M[$z$v])); done
                   for v in 1 2 3 4 5; do M[$x$v]=${r[v]}; done ;;
                2) rand_literal; echo "$x $op= $LIT;" >> "$TMP/prog.hoi"
                   for v in 1 2 3 4 5; do M[$x$v]=$((M[$x$v] + sign * LC[v])); done ;;
            esac
            echo "print($x);" >> "$TMP/prog.hoi"
            expected+=("$(show "$x")")
        done

        run_hoi "$TMP/prog.hoi"
        local reason=$(crash_reason)
        if [[ -z $reason ]]; then
            if (( CODE != 0 )); then reason="exit code $CODE"
            elif [[ $(canon < "$TMP/out") != "$(printf '%s\n' "${expected[@]}")" ]]; then
                reason="result differs from the model"
                printf '%s\n' "${expected[@]}" > "$FAILDIR/sets_$((SEED + it)).expected"
            fi
        fi
        [[ -n $reason ]] && save "sets_$((SEED + it))" "$reason"
    done
}

# --- soup: nearly valid programs, sometimes damaged by a random token ---
ATOMS=(a b a b 0 1 2 300 -1 -6 -100 1i -1i 1.5 1e9 '"s"' '{}' '{1}' '{1, 2}' 'seq(0)' 'seq(1)' 'seq(3)')
NOISE=('=' '+' '-' '==' '(' ')' '{' '}' ',' ';' if then else while begin end pop '"' '/*' '*/' '//' @)

atom() { A=${ATOMS[RANDOM % ${#ATOMS[@]}]}; }

expr() { # result in E
    atom; E=$A
    case $((RANDOM % 8)) in
        0) atom; E="$E + $A" ;;
        1) atom; E="$E - $A" ;;
        2) atom; E="$E == $A" ;;
        3) E="pop $E" ;;
        4) atom; E="{$E, $A}" ;;
        5) E="($E)" ;;
    esac
}

stmt() { # result in S
    local v=a; (( RANDOM % 2 )) && v=b
    expr
    case $((RANDOM % 7)) in
        0|1) S="$v = $E;" ;;
        2)   S="$v += $E;" ;;
        3)   S="$v -= $E;" ;;
        4)   S="print($E);" ;;
        5)   S="if $E then print($v); else $v = 1; end" ;;
        6)   S="while $v begin x = pop $v; end" ;;
    esac
}

fuzz_soup() {
    local it i len reason
    for ((it = 0; it < N; it++)); do
        RANDOM=$((SEED + it))
        len=$((RANDOM % 6 + 1))
        {
            echo "a = {1, 2}; b = seq(3);"
            for ((i = 0; i < len; i++)); do
                stmt; echo "$S"
                (( RANDOM % 25 == 0 )) && echo "${NOISE[RANDOM % ${#NOISE[@]}]}"
            done
        } > "$TMP/prog.hoi"
        run_hoi "$TMP/prog.hoi"
        reason=$(crash_reason)   # a clean error is accepted
        [[ -n $reason ]] && save "soup_$((SEED + it))" "$reason"
    done
}

echo "seed=$SEED iterations=$N"
case $MODE in
    sets) fuzz_sets ;;
    soup) fuzz_soup ;;
    all)  fuzz_sets; fuzz_soup ;;
    *)    echo "unknown mode: $MODE" >&2; exit 2 ;;
esac
echo "$failures failure(s), programs saved in $FAILDIR"
(( failures == 0 ))
