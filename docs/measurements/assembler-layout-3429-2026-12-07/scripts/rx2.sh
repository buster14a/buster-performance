#!/bin/bash
# rx2.sh: after rx.sh, the relaxation change (ar) with the final check's one validation a record (av), and with it only
# for the records that changed since matching (aw), against main (am): the objects, then benchmark-assembler's phases
# on the real inputs and three sizes of each workload, the turn order rotating by round, each turn under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3429 EXCLUSIVE_TITLE='assembler layout relaxation' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3429
L=~/buster-fast-bench/exclusive.sh
until test -f rx.done; do sleep 10; done
commit=$(cat at.commit)
[ -f compiler-av ] || ./mka.sh av $commit relax-v.patch
[ -f compiler-aw ] || ./mka.sh aw $commit relax-w.patch
[ -f compiler-av ] && [ -f compiler-aw ] || { echo build > rx2.done; exit 1; }
mkdir -p rx2
inputs="sqlite3-gcc sqlite3-clang-intel lvm-clang sqlite3-gcc-g"
: > rx2/objects.txt
for i in $inputs; do
    ./compiler-am assemble -o rx2/$i.am.o inputs/$i.s > rx2/$i.am.log 2>&1; a=$?
    for c in av aw; do
        ./compiler-$c assemble -o rx2/$i.$c.o inputs/$i.s > rx2/$i.$c.log 2>&1; b=$?
        cmp -s rx2/$i.am.o rx2/$i.$c.o; echo "$i $c main=$a change=$b differ=$?" >> rx2/objects.txt
    done
done
rm -f rx2/*.o
cat > rx2/turn.sh <<'TURN'
#!/bin/bash
# turn.sh ORDER: the real inputs, then three sizes of each workload, by the compilers in ORDER.
for i in sqlite3-gcc sqlite3-clang-intel lvm-clang sqlite3-gcc-g; do
    [ -f inputs/$i.s ] || continue
    for c in $1; do
        echo "$c $i 0 $(taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/$i.s 2>&1 | tail -1)" >> rx2/gate.txt
    done
done
for w in att mixed registers simd; do
    for n in 16 256 2048; do
        for c in $1; do
            echo "$c $w $n $(taskset -c 2 ./compiler-$c benchmark-assembler --workload $w --functions $n 2>&1 | tail -1)" >> rx2/gate.txt
        done
    done
done
TURN
chmod +x rx2/turn.sh
: > rx2/gate.txt
orders=("am ar av aw" "aw av ar am" "ar am aw av" "av aw am ar" "am av ar aw" "aw ar av am")
for order in "${orders[@]}"; do $L ./rx2/turn.sh "$order"; done
echo done > rx2.done
