#!/bin/bash
# piped22.sh COMPILER CENSUS: each unit CENSUS (first2.sh with EXTRA=-w) found the tape path writing, compiled again
# with --tape-pipe and compared with the census's plain object.
set -u
L=/home/user/buster/build/selfhost-4252
compiler=$1; census=$2
cd /home/user/buster/build/p3-wt || exit 1
mapfile -d '' -t flags < <(tr '\0' '\n' < $L/flags.argv | grep -v -x -e -O3 -e -Wall -e -Werror | tr '\n' '\0')
flags+=(-w)
i=0; same=0; differ=0
while IFS=$'\t' read -r s st tape; do
    [ "$s" = done ] && break
    o="$census/unit-$(printf %04d $i).o"
    if [ "$tape" = 1 ]; then
        timeout 900 "$compiler" --lanes 1 --tape-pipe "${flags[@]}" -c -o "$census/piped-$i.o" "$s" > "$census/piped-$i.log" 2>&1
        if cmp -s "$o" "$census/piped-$i.o"; then same=$((same+1)); else differ=$((differ+1)); echo "DIFFERS $s"; fi
    fi
    i=$((i+1))
done < "$census/status.tsv"
echo "piped=plain $same, differ $differ"
