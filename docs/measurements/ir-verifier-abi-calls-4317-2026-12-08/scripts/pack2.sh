#!/bin/bash
# pack2.sh: gathers the #4317 record's files under record4317/ (raw gate directories as .tar.xz).
cd ~/buster-fast-bench/3449-claude-epic || exit 1
rm -rf record4317; mkdir -p record4317/gates record4317/rows record4317/builds record4317/scripts record4317/patches
for g in g11 g12 g13 g14 g15 g16; do
    [ -f $g.md ] || continue
    cp $g.md record4317/gates/
    tar cf - $g | xz -9 -T4 > record4317/gates/$g-raw.tar.xz
done
for w in w1 w2 w3 w4 w5 w6 w7 w8 w9 w10 w11 w12 w13 w14; do
    [ -d $w ] || continue
    mkdir -p record4317/rows/$w
    cp $w.md record4317/rows/ 2>/dev/null
    cp $w/rows.txt $w/start $w/end record4317/rows/$w/ 2>/dev/null
done
cp count1.txt record4317/rows/ 2>/dev/null
cp base-3a7ab4d4.commit record4317/builds/
for v in b0 r1 r2 r3 r4 r5 r6 b1 f1; do
    cp compiler-$v.sha256 compiler-t$v.sha256 mk-$v.status tests-$v.status record4317/builds/ 2>/dev/null
done
cp chain13.status chain14.status chain15.status chain16.status chain17.status chain18.status chain19.status chain22.status chain23.status symbols-b1.txt symbols-f1.txt record4317/builds/ 2>/dev/null
cp mk.sh tests.sh gate.sh gate_table.py rows.sh rows_table.py count1.sh ticks_patch.py chain13.sh chain14.sh chain15.sh chain16.sh chain17.sh chain18.sh chain19.sh chain22.sh chain23.sh pack2.sh record4317/scripts/ 2>/dev/null
cp b0.patch r1.patch r2.patch r3.patch r4.patch r5.patch r6.patch b1.patch f1.patch record4317/patches/
du -sh record4317; du -sh record4317/* | tr "\n" " "
echo done > pack2.status
