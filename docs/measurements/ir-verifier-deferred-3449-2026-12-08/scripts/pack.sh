#!/bin/bash
# pack.sh: gathers the record's files under record/ (raw gate directories as .tar.xz).
cd ~/buster-fast-bench/3449-claude-epic || exit 1
rm -rf record; mkdir -p record/gates record/census record/builds record/profile record/scripts record/patches
for g in g0 g1 g2 g3 g4 g5 g6 g7 g8 g9 g10; do
    cp $g.md record/gates/
    tar cf - $g | xz -9 -T4 > record/gates/$g-raw.tar.xz
done
for o in o6 o10; do
    mkdir -p record/census/$o
    cp $o/census.txt $o/objects.txt $o/status.txt record/census/$o/
    cp $o/census-*.bin record/census/$o/
    tar cf - $o/objects-*.txt | xz -9 > record/census/$o/objects-sha256.tar.xz
done
cp base.commit *.sha256 mk-*.status mkc-*.status tests-*.status chain*.status commit-identical.txt record/builds/ 2>/dev/null
tar cf - p1 p2 y1 | xz -9 > record/profile/profiles.tar.xz
cp p2/samples-*.txt record/profile/ 2>/dev/null
cp *.sh *.py record/scripts/
cp *.patch record/patches/
du -sh record; du -sh record/* | tr "\n" " "
echo done > pack.status
