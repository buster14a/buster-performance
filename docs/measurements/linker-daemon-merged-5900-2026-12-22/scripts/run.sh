#!/bin/bash
# run.sh BASE HEAD LINE VARIANTS INPUT ROUNDS SEED RAW [EDIT...]: each edit's arms interleaved, in two fresh daemons, which hold
# at most two links each (the daemon keeps 512 MB of them); then each last output against a fresh link's.
base=$1; head=$2; line=$3; variants=$4; input=$5; rounds=$6; seed=$7; raw=$8; shift 8; here=$(cd $(dirname $0) && pwd); status=0; : > $raw
for e in "${@:-text}"; do
    d=$(mktemp -d /dev/shm/e5900.XXXX); $base --daemon --socket $d/b.sock 2>/dev/null & p=$!; $head --daemon --socket $d/h.sock 2>/dev/null & q=$!
    while [ ! -S $d/b.sock ] || [ ! -S $d/h.sock ]; do sleep .01; done
    bash $here/arms.sh $d $input $e $base $head $line $variants > $d/arms && $here/edits3 $d/arms $rounds $seed >> $raw || status=1
    while IFS=$'\t' read -r -a f; do env -u BUSTER_LD_SOCKET "${f[@]:5:${#f[@]}-6}" $d/fresh 2>/dev/null && cmp ${f[-1]} $d/fresh || { echo "$input ${f[0]}: the last output differs"; status=1; }; done < $d/arms
    $base --stop --socket $d/b.sock; $head --stop --socket $d/h.sock; wait $p $q; rm -r "${d:?}"
done
exit $status
