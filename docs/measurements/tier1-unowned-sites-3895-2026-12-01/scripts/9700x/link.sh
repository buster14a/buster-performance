#!/usr/bin/env bash
# Step 1 (#3824's link.sh, Lua alone): each revision's 33 objects linked by cc in ORDERS orders (order 0 the usual one,
# the others shuf's seeded by the order's number), from obj-REV/oORDER where that exists (the third campaign's objects,
# each order's own function offsets, pad.py), else obj-REV; then every executable checked, each script's output against clang
# -O0's. Links and checks are one hold of the lock.
set -u
. $(dirname $0)/common.sh
ORDERS=${ORDERS:-33}
files="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
scripts="calls tables strings arithmetic closures"
LUAHOT="luaV_execute luaD_precall luaV_finishset match str_gsub rehash"
cd $W || exit 1
rm -rf exe; mkdir -p exe check
: > orders.txt
for o in $(seq 0 $((ORDERS - 1))); do
    if [ $o = 0 ]; then perm="$files"; else perm=$(echo $files | tr ' ' '\n' | shuf --random-source=<(yes $o) | tr '\n' ' '); fi
    echo "$o $perm" >> orders.txt
done
cat > links-checks.sh <<LINKS
#!/usr/bin/env bash
cd $W || exit 1
status=0
while read -r o perm; do
    for t in $REVS; do
        d=$W/obj-\$t/o\$o; [ -d \$d ] || d=$W/obj-\$t
        objs=""; for f in \$perm; do objs="\$objs \$d/\$f.o"; done
        cc -o $W/exe/lua-\$t-o\$o \$objs -lm -ldl || status=1
    done
done < orders.txt
cd $I/lua || exit 1
for e in $W/exe/lua-*; do
    bad=''
    for s in $scripts; do \$e \$s.lua > $W/check/out.txt 2>&1; rc=\$?; { [ \$rc = 0 ] && cmp -s $W/check/out.txt $I/ref/\$s-clang0.out; } || bad="\$bad \$s:\$rc"; done
    echo "exe/\$(basename \$e) \${bad:-ok}" >> $W/checks.txt
done
exit \$status
LINKS
chmod +x links-checks.sh
: > checks.txt
$L timeout -k 5 1200 ./links-checks.sh
echo "$(date -u +%FT%TZ) links and checks exit $?: $(awk '{print $2}' checks.txt | sort | uniq -c | tr '\n' ' ')" >> $W/chain.log
status=0
grep -vq ' ok$' checks.txt && status=1
[ $(wc -l < checks.txt) = $(( ORDERS * $(echo $REVS | wc -w) )) ] || status=1
(cd exe && sha256sum *) > executables.sha256
for e in exe/*; do echo "$e $(stat -c %s $e) $(nm $e | awk -v h=" $LUAHOT " 'index(h, " " $3 " ") { printf "%s=%s ", $3, $1 }')"; done > addresses.txt
exit $status
