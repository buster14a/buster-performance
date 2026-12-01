#!/usr/bin/env bash
# Step 1 (the first #3824 record's link.sh, speedtest1 alone: Lua's executables are the same bytes on base and head):
# speedtest1 after a padding object of each SHIFTS' bytes, each checked by its --verify hash. One hold of the lock.
set -u
. $(dirname $0)/common.sh
SHIFTS=${SHIFTS:-0 528 1056 1584 2112 2640 3168 3696}
STOPTS="--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1"
HASH="1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739"
STHOT="sqlite3VdbeExec sqlite3BtreeIndexMoveto sqlite3BtreeTableMoveto sqlite3VdbeRecordCompareWithSkip sqlite3VdbeSerialGet"
cd $W || exit 1
rm -rf exe; mkdir -p exe pad check
: > orders.txt
for n in $SHIFTS; do printf '\t.text\n\t.skip %d, 0xcc\n' $n | clang -c -x assembler -o pad/pad$n.o -; done
cat > links-checks.sh <<LINKS
#!/usr/bin/env bash
cd $W || exit 1
status=0
for n in $SHIFTS; do for t in base head; do cc -o $W/exe/st-\$t-s\$n $W/pad/pad\$n.o $W/obj-\$t/speedtest1.o -lm || status=1; done; done
for e in $W/exe/st-*; do
    d=\$(mktemp -d /dev/shm/st3824r.XXXXXX) && mkdir \$d/db \$d/tmp && cd \$d/db && SQLITE_TMPDIR=\$d/tmp \$e $STOPTS --verify speedtest1.db > $W/check/st.txt 2>&1; rc=\$?; cd $W; rm -rf \$d
    if [ \$rc = 0 ] && grep -qx "Verification Hash: $HASH" $W/check/st.txt; then echo "exe/\$(basename \$e) ok" >> $W/checks.txt; else echo "exe/\$(basename \$e) failed:\$rc \$(grep 'Verification Hash' $W/check/st.txt)" >> $W/checks.txt; fi
done
exit \$status
LINKS
chmod +x links-checks.sh
: > checks.txt
$L timeout -k 5 600 ./links-checks.sh
echo "$(date -u +%FT%TZ) links and checks exit $?: $(awk '{print $2}' checks.txt | sort | uniq -c | tr '\n' ' ')" >> $W/chain.log
status=0
grep -vq ' ok$' checks.txt && status=1
[ $(wc -l < checks.txt) = $(( $(echo $SHIFTS | wc -w) * 2 )) ] || status=1
(cd exe && sha256sum *) > executables.sha256
for e in exe/*; do echo "$e $(stat -c %s $e) $(nm $e | awk -v h=" $STHOT " 'index(h, " " $3 " ") { printf "%s=%s ", $3, $1 }')"; done > addresses.txt
exit $status
