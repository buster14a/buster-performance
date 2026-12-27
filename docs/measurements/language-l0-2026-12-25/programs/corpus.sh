#!/bin/bash
# Rebuild the input files out of tree. Run twice in different empty directories.
set -euo pipefail
export LC_ALL=C
here=$(dirname "$(realpath "$0")")
mkdir -p "$1"
out=$(realpath "$1")
buster=$(realpath "$2")
src=affc7f112399a250a55beb29fded102f6749fa0c
cd "$out"
mkdir checkout tmp
make -j4 -f "$here/Makefile" check-reference from original pack count to limits
git -C "$buster" archive "$src" -- src tools cmake build.sh CMakeLists.txt | tar x -C checkout
( cd checkout && bash "$here/units.sh" "$out/units" ) > units.tsv
mapfile -t roots < <(cut -f1 units.tsv)
./from "${roots[@]}" 2> from.log
./pack > translation.tsv
mapfile -t sets < <(tail -n +2 translation.tsv | cut -f1)
./original "${sets[@]}" < all/list 2> original.log
for set in "${sets[@]}"; do
    while read -r u count; do
        for arm in plain checked; do ./to "$arm" "$set/$u.bbb" "$set/$u.$arm.c"; done
        if [[ $set == all ]]; then ./to test "$set/$u.bbb" "tmp/$u.test.c" "tmp/$u.driver.c"; fi
    done < "$set/list"
done
./count "${sets[@]}" > tokens.tsv
awk -F'\t' 'NR==FNR{if(FNR>1){c[$1]=$7;b[$1]=$8;w[$1]=$9;t[$1]=$5+$6}next}
    $2=="bbb" && ($5!=t[$1]||$7!=b[$1]||$8!=w[$1]){print "Buster recount failed", $1,$5,t[$1],$7,b[$1],$8,w[$1];bad=1}
    $2=="orig.c" && $7!=c[$1]{print "C recount failed", $1,$7,c[$1];bad=1}
    END{exit bad+0}' translation.tsv tokens.tsv
./limits > edges.bbb
./to test edges.bbb edges.test.c edges.driver.c
./to test "$here/sanity.bbb" sanity.test.c sanity.driver.c
awk -F'\t' '{k[$14]++;c[$14]+=$6;b[$14]+=$7;out[$14]+=$8}
    END{for(i in k)printf "%d\t%s\t%d\t%d\t%d\n",k[i],i,c[i],b[i],out[i]}' attempts.tsv | sort -rn > reasons.tsv
awk -F'\t' '{for(j=9;j<=11;j++){k=$j>256?3:$j>128?2:$j>64?1:0; a[j,k]++} wide+=($12>64);dict+=($9>256||$10>256||$11>256);both+=($12>64 && ($9>256||$10>256||$11>256));}
    END{print "statements-over-limit-functions",wide;print "dictionary-over-limit-functions",dict;print "both",both}' attempts.tsv > limits.txt
awk -F'\t' '{for(j=11;j<=13;j++){k=$j>128?2:$j>64?1:0; a[j,k]++; size[j,k]+=$9}}
    END{for(j=11;j<=13;j++)for(k=0;k<3;k++)print j-10,64*(2^k),a[j,k]+0,size[j,k]+0}' facts.tsv >> limits.txt
# Hash every generated compiler input, including categories, in a stable order.
for set in "${sets[@]}"; do
    sha256sum "$set"/list "$set"/*.ids "$set"/*.bbb "$set"/*.c > "$set.sha256"
done
sha256sum units/*.i > units.sha256
sha256sum tmp/*.c *.bridge *.bbb *.c > harness.sha256
sha256sum *.sha256 units.tsv attempts.tsv facts.tsv imports.tsv bodies.bbb translation.tsv tokens.tsv reasons.tsv limits.txt > inputs.lock
head -5 tokens.tsv
head -3 reasons.tsv
tail -1 from.log
