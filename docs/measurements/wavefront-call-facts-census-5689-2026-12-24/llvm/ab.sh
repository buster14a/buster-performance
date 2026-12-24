#!/bin/bash
# ab.sh W UNIT: the unit's bitcode through each pipeline, and what ipsccp removes behind "none", after inlining
cd $1/llvm; u=$2
for a in all none nodae; do opt-23 -passes="$(cat $a.txt)" $u.bc -o $u.$a.bc 2>/dev/null || echo FAIL $u $a; done
# behind the whole pipeline: cleanup alone against ipsccp and the same cleanup
c='function(sccp,instcombine<no-verify-fixpoint>,simplifycfg,adce),deadargelim,globaldce'
opt-23 -passes="$c,$c" $u.none.bc -o $u.clean.bc; opt-23 -passes="ipsccp,$c,$c" $u.none.bc -o $u.late.bc
for a in all none nodae clean late; do printf '%s %s instructions %s functions %s\n' $u $a "$(llvm-dis-23 $u.$a.bc -o - | awk '/^define/ {f=1} /^}/ {f=0} f && /^  [^ ]/ && !/^  #dbg/ && !/^  (;|])/ {n++} END {print n}')" "$(llvm-dis-23 $u.$a.bc -o - | grep -c '^define')"; done
