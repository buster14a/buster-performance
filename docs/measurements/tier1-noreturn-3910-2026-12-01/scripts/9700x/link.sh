#!/usr/bin/env bash
# Step 1 (#3895's link.sh and #3824's for speedtest1): each revision's Lua objects linked by cc in ORDERS orders (order 0
# the usual one, the others shuf's seeded by the order's number), each order's objects its own (obj-REV/oORDER, pad.py's
# function offsets); speedtest1's object of each padding (obj-REV/sPADDING, pad.py's offsets by the padding's number)
# linked alone. Then every executable checked: each Lua script's output against clang -O0's, speedtest1's --verify hash.
# Links and checks are one hold of the lock.
set -u
. $(dirname $0)/common.sh
ORDERS=${ORDERS:-33}
PADDINGS=${PADDINGS:-32}
files="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
scripts="calls tables strings arithmetic closures"
STOPTS="--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1"
HASH="1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739"
LUAHOT="luaV_execute luaD_precall luaV_finishset match str_gsub rehash luaV_idiv luaG_runerror"
cd $W || exit 1
rm -rf exe; mkdir -p exe check
: > orders.txt
for o in $(seq 0 $((ORDERS - 1))); do
    if [ $o = 0 ]; then perm="$files"; else perm=$(echo $files | tr ' ' '\n' | shuf --random-source=<(yes $o) | tr '\n' ' '); fi
    echo "$o $perm" >> orders.txt
done
seq 0 $((PADDINGS - 1)) > paddings.txt
cat > links-checks.sh <<LINKS
#!/usr/bin/env bash
cd $W || exit 1
status=0
while read -r o perm; do
    for t in $REVS; do
        objs=""; for f in \$perm; do objs="\$objs $W/obj-\$t/o\$o/\$f.o"; done
        cc -o $W/exe/lua-\$t-o\$o \$objs -lm -ldl || status=1
    done
done < orders.txt
for p in \$(cat paddings.txt); do for t in $REVS; do cc -o $W/exe/st-\$t-s\$p $W/obj-\$t/s\$p/speedtest1.o -lm || status=1; done; done
cd $I/lua || exit 1
for e in $W/exe/lua-*; do
    bad=''
    for s in $scripts; do \$e \$s.lua > $W/check/out.txt 2>&1; rc=\$?; { [ \$rc = 0 ] && cmp -s $W/check/out.txt $I/ref/\$s-clang0.out; } || bad="\$bad \$s:\$rc"; done
    echo "exe/\$(basename \$e) \${bad:-ok}" >> $W/checks.txt
done
cd $W || exit 1
for e in $W/exe/st-*; do
    d=\$(mktemp -d /dev/shm/st3910.XXXXXX) && mkdir \$d/db \$d/tmp && cd \$d/db && SQLITE_TMPDIR=\$d/tmp \$e $STOPTS --verify speedtest1.db > $W/check/st.txt 2>&1; rc=\$?; cd $W; rm -rf \$d
    if [ \$rc = 0 ] && grep -qx "Verification Hash: $HASH" $W/check/st.txt; then echo "exe/\$(basename \$e) ok" >> $W/checks.txt; else echo "exe/\$(basename \$e) failed:\$rc \$(grep 'Verification Hash' $W/check/st.txt)" >> $W/checks.txt; fi
done
exit \$status
LINKS
chmod +x links-checks.sh
: > checks.txt
$L timeout -k 5 1200 ./links-checks.sh
echo "$(date -u +%FT%TZ) links and checks exit $?: $(awk '{print $2}' checks.txt | sort | uniq -c | tr '\n' ' ')" >> $W/chain.log
status=0
grep -vq ' ok$' checks.txt && status=1
[ $(wc -l < checks.txt) = $(( (ORDERS + PADDINGS) * $(echo $REVS | wc -w) )) ] || status=1
(cd exe && sha256sum *) > executables.sha256
for e in exe/*; do echo "$e $(stat -c %s $e) $(nm $e | awk -v h=" $LUAHOT sqlite3VdbeExec " 'index(h, " " $3 " ") { printf "%s=%s ", $3, $1 }')"; done > addresses.txt
exit $status
