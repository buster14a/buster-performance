#!/bin/bash
# Reads each unit and compares the answers with clang's. usage: answers.sh BIN TAPES KEYS OUT [UNIT...]
here=$(cd "$(dirname "$0")" && pwd)
export here BIN=$1 TAPES=$2 KEYS=$3 OUT=$4
shift 4
mkdir -p "$OUT"
one()
{
    timeout 60 "$BIN" check "$TAPES/$1.tape" "$OUT/$1.got" 2> "$OUT/$1.log" || echo "$1 failed"
    python3 -I "$here/answers.py" "$1" "$TAPES/$1.tape" "$KEYS/$1.key" "$OUT/$1.got"
}
export -f one
printf 'unit\tfunctions\tread\ttokens\tread_%%\texpressions\tmatched_%%\tcompared\ttype_waits\ttype_falsely_settled\ttype_falsely_waiting\tany_waits\tany_falsely_settled\tany_falsely_waiting\tnames_bound\twrongly\n'
printf '%s\n' "$@" | xargs -P "$(nproc)" -I{} bash -c 'one {}'
