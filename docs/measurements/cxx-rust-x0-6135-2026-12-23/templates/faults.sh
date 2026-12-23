#!/bin/bash
# Plants one fault in what the methods keep, a kind at a time, and checks that the digest sees it.
# usage: faults.sh BIN_SIDE BIN_TAPE TAPES KEYS UNIT WANT   (WANT: the re-reading method's digests)
side=$1 tape=$2 tapes=$3 keys=$4 unit=$5 want=$6
# A trial of each, four at a time.
for bin in "$side" "$tape"; do
    for fault in $(seq 1 30); do
        got=$(X0_FAULT=$fault timeout 20 "$bin" time "$tapes/$unit.tape" "$keys/$unit.key" "$keys/$unit.headers.key" digest 2> /tmp/x0-fault.$$)
        kind=$(cat /tmp/x0-fault.$$ | grep fault)
        [ -z "$kind" ] && continue
        n=$(diff <(echo "$got") "$want" | grep -c '^<')
        echo "$(basename "$bin") $kind: $n instances differ"
    done
done
rm -f /tmp/x0-fault.$$
