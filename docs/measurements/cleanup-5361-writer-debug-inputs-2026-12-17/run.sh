#!/bin/sh
# Runs on benchpress, detached, after run.sh. Builds the third piece (the writers' DWARF-unit inputs removed) under its
# own hold of the lock, then runs five benchmarks in interleaved rounds against the second piece's build, each run
# under its own hold, the order of the arms alternating by round. Here `base` is run.sh's `head` (62444cee) and `head`
# is `p3` (055e7dc0).
set -u
export EXCLUSIVE_OWNER=claude-5361
export EXCLUSIVE_TITLE='Cleanup #5361: writers DWARF-unit inputs removed, A/B'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5361
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5361
cd $W || exit 1
while ! grep -q '^DONE' $W/out/status.txt; do sleep 20; done
mkdir -p $W/out3
(cd $W/p3 && timeout -k 5 900 $X ./build.sh --config Release > $W/out3/build.head.txt 2>&1; echo "build p3 exit $?" >> $W/out3/status.txt)
[ -x $W/p3/build/compiler ] || { echo "build p3 unusable" >> $W/out3/status.txt; exit 1; }
sha256sum $W/head/build/compiler $W/p3/build/compiler >> $W/out3/status.txt
for round in 1 2 3 4 5; do
    for bench in object-writer assembler executable link foreign; do
        if [ $((round % 2)) = 1 ]; then order="base head"; else order="head base"; fi
        for arm in $order; do
            case $arm in base) tree=head ;; *) tree=p3 ;; esac
            case $bench in link) options="--linkers link-foreign" ;; *) options="" ;; esac
            timeout -k 5 600 $X $W/$tree/build/compiler benchmark-$bench $options > $W/out3/$bench.$arm.$round.txt 2> $W/out3/$bench.$arm.$round.err
            echo "$bench $arm $round exit $?" >> $W/out3/status.txt
        done
    done
done
echo DONE >> $W/out3/status.txt
