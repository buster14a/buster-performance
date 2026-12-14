#!/usr/bin/env bash
cd -- "$(dirname -- "$0")"
export EXCLUSIVE_OWNER=claude-tape-probes EXCLUSIVE_TITLE='tape path scaling probes' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntrHihLRyddv51fbsu
X=~/buster-fast-bench/exclusive.sh
L=~/buster-fast-bench/4250-claude/lists
$X timeout -k 5 60 env BUSTER_EXIT_HELPER=0 ./compiler-sff bake-tables ./compiler-sff.baked > ab-sff.log 2>&1; chmod +x compiler-sff.baked
$X timeout -k 5 120 ./wrap.sh ./compiler-5edd8062.baked > wrap.txt 2>&1
K="assign_neg:50000 assign_pos:50000 null_assign:50000 ret_neg:50000 cmp_neg:50000 str_assign:50000 struct_assign_member:50000 array_of_struct:50000"
rm -f ab-base.tsv ab-sff.tsv ab-base2.tsv ab-sff2.tsv
$X timeout -k 5 150 ./run.sh ./compiler-5edd8062.baked ab-base.tsv $K > /dev/null 2>&1
$X timeout -k 5 150 ./run.sh ./compiler-sff.baked ab-sff.tsv $K > /dev/null 2>&1
$X timeout -k 5 150 ./run.sh ./compiler-sff.baked ab-sff2.tsv $K > /dev/null 2>&1
$X timeout -k 5 150 ./run.sh ./compiler-5edd8062.baked ab-base2.tsv $K > /dev/null 2>&1
for round in 1 2 3; do
    for c in 5edd8062 sff; do
        $X timeout -k 5 100 ./units.sh ./compiler-$c.baked $L/sqlite.A ab-units-$c.tsv 1 1 ''
        $X timeout -k 5 100 ./units.sh ./compiler-$c.baked $L/lua.A ab-units-$c.tsv 1 100 ''
    done
done
echo done > ab-sff.done
