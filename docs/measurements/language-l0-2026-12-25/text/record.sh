#!/bin/bash
# Recompute the published stage statistics and verify the schedule.
set -euo pipefail
export LC_ALL=C
here=$(dirname "$(realpath "$0")")
mkdir -p "$1"
out=$(realpath "$1")
cd "$here"
clang -O2 -Wall -Wextra -Werror ../control/summary.c -o "$out/summary"
comparison() {
    local run=$1 rounds=$2 base=$3 arms=$4
    local samples=results/$run.txt
    awk -v rounds="$rounds" -v start="$base" -v arms="$arms" '
        BEGIN{split("0 1056 2112 3168",pads);split("fresh steady light",modes)}
        $1=="corpus" {if($3!=94 || $5!=10207316 || $7!=2265184 || $9!=0 || $11!=0)bad=1;checked++}
        $1~/^scan[0-9]+$/{
            r=int(n/(12*arms));a=int(n/(3*arms))%4;m=int(n/arms)%3;v=n%arms
            if($1!="scan" (start+(v+r+a+m)%arms) || $2!=pads[1+(r+a)%4] || $3!=modes[1+(r+a+m)%3] ||
               $4!=r || $5!=2265184 || NF!=12 || $11<=0 || $12/$11<0.995 || $12>$11){bad=1}
            n++
        }
        END{exit bad || checked!=arms || n!=rounds*12*arms}' "$samples"
    "$out/summary" "$rounds" "$((12*arms))" < "$samples" > "$out/$run.tsv"
    cmp "$out/$run.tsv" "results/$run.tsv"
    awk -v run="$run" '
        $2=="fresh" {
            if(!n[$1]++ || $6<lo[$1])lo[$1]=$6
            if($6>hi[$1])hi[$1]=$6
            if($15>bound[$1])bound[$1]=$15
            if($9>ns[$1])ns[$1]=$9
            if($10>instructions[$1])instructions[$1]=$10
            if($12>misses[$1])misses[$1]=$12
        }
        END{for(i in n){if(n[i]!=4)exit 1;print run,i,lo[i],hi[i],bound[i],ns[i],instructions[i],misses[i]}}' "$out/$run.tsv" | sort
}
echo 'hold variant min_cycles max_cycles max_upper95 max_ns max_instructions max_misses'
comparison first 15 1 3
comparison second 13 3 5
