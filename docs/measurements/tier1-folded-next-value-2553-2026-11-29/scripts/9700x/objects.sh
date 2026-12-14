#!/usr/bin/env bash
# Step 2: each compiler builds speedtest1 as one unit (speedtest1-unity.c), --tier1 -fno-asynchronous-unwind-tables
# --tier1-report, and links it after a padding object of each shift's bytes; then each executable's --verify hash.
# One hold for the objects and links, one for the checks.
set -u
. $(dirname $0)/common.sh
unset CPATH C_INCLUDE_PATH
cd $W || exit 1
mkdir -p pad exe check
for n in $SHIFTS; do printf '\t.text\n\t.skip %d, 0xcc\n' $n | clang -c -x assembler -o pad/pad$n.o -; done
cat > build-objects.sh <<B
#!/usr/bin/env bash
set -e
for t in base head; do
    mkdir -p $W/obj-\$t && cd $W/obj-\$t
    $W/\$t/build/compiler --tier1 -fno-asynchronous-unwind-tables --tier1-report $SQLFLAGS -I$I/sqlite -c -o speedtest1.o $I/st/speedtest1-unity.c > speedtest1.report 2>&1
    for n in $SHIFTS; do cc -o $W/exe/st-\$t-s\$n $W/pad/pad\$n.o $W/obj-\$t/speedtest1.o -lm; done
done
B
cat > checks.sh <<C
#!/usr/bin/env bash
for e in $W/exe/st-*; do
    d=\$(mktemp -d /dev/shm/st2553r.XXXXXX) && mkdir \$d/db \$d/tmp && cd \$d/db && SQLITE_TMPDIR=\$d/tmp \$e $STOPTS --verify speedtest1.db > $W/check/st.txt 2>&1; rc=\$?; cd $W; rm -rf \$d
    if [ \$rc = 0 ] && grep -qx "Verification Hash: $HASH" $W/check/st.txt; then echo "exe/\$(basename \$e) ok"; else echo "exe/\$(basename \$e) failed:\$rc"; fi
done
C
chmod +x build-objects.sh checks.sh
$L timeout -k 5 600 ./build-objects.sh
log "objects exit $?"
$L timeout -k 5 600 ./checks.sh > checks.txt
log "checks: $(awk '{print $2}' checks.txt | sort | uniq -c | tr '\n' ' ')"
(cd exe && sha256sum *) > executables.sha256
(sha256sum obj-*/speedtest1.o) > objects.sha256
! grep -vq ' ok$' checks.txt && [ $(wc -l < checks.txt) = 16 ]
