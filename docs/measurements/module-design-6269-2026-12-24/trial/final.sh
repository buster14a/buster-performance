#!/bin/bash
# final.sh: every proof of the module design on the tree of wt-modules, into $S/final
S=/work; T=$S/trial; W=/work/buster; O=$S/final; cd $W
export CLANG=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin/clang; M=$O/modules; cp build/modules $M; git rev-parse HEAD > $O/tree.txt; git rev-parse origin/main >> $O/tree.txt
{ $M check; echo "exit $?"; } > $O/check.txt 2>&1
{ $M --self-test tests/ci/modules; echo "exit $?"; } > $O/self-test.txt 2>&1
{ time $M check; } > $O/time.txt 2>&1
$M offers > $O/offers.txt; $M circles > $O/circles.txt; $M --as-is circles > $O/circles-as-is.txt; $M summary > $O/summary.md; $M uses > $O/uses.txt
$M state WfEngine WfOptCtx WfOptUnitStore WfOptCfg WfOptFnDesc CxxUnit CxxTape CxxRun CxxSpan ForeignLink > $O/state.txt
$M raw buster-wf-cc buster-wf-opt buster-wf-cxx buster-ld buster-wf > $T/raw.txt
H="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"; L="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
{ for x in "cc buster-wf-cc tools/wavefront/wf_cc.c" "opt buster-wf-opt tools/wavefront/wf_opt_cc.c" "cxx buster-wf-cxx tools/wavefront/wf_cxx.c" "ld buster-ld src/buster/compiler/buster_ld.c" "wf buster-wf tools/wavefront/wf_driver.c"; do set -- $x; rm -f $T/$1/$2-modules $T/$1/$2-today
  python3 -I $T/make.py $T/$1 $2 > $O/make-$1.txt 2>&1; $T/compile.sh $T/$1 $2 | tail -3
  case $1 in ld) (cd $T/ld && clang o.$2/*.o -o $2-modules -lm -ldl);; wf) ;; *) (cd $T/$1 && clang o.$2/*.o -o $2-modules $L); F="$(sed -n "s/^$2 compile //p" tools/wavefront/drivers.flags)"; clang $F $H -w -Isrc -Itools/wavefront $3 -o $T/$1/$2-today $L;; esac
  [ $1 = wf ] || $T/samecode.sh $T/$1 $2 $3 2>&1 | head -12; done
  echo "objects, buster-wf-cc:"; $T/objects.sh $T/cc/buster-wf-cc-today $T/cc/buster-wf-cc-modules
  echo "objects, buster-wf-opt -O2:"; $T/objects.sh $T/opt/buster-wf-opt-today $T/opt/buster-wf-opt-modules -O2
  echo "objects, buster-wf-opt -O0:"; $T/objects.sh $T/opt/buster-wf-opt-today $T/opt/buster-wf-opt-modules -O0
  X=$T/cxx/buster-wf-cxx-modules; for a in "--fixtures $X $CLANG tests/wavefront/cxx" "--places $X $CLANG" "--facts $X $CLANG" "--generate $X $CLANG 1 200"; do $T/bin/wf_cxx_check $a 2>&1 | tail -1; done
  Z=$S/ldtest; cp $T/ld/buster-ld-modules $Z/buster-ld; (cd $Z; ./test-client ./buster-ld ./ldc ./ldc-libc 2>&1 | tail -1; ./test-daemon --client client/buster-ldc ./buster-ld 2>&1 | tail -1); } > $O/trial.txt 2>&1
{ $M plant 2 31; echo "exit $?"; } > $O/plant.txt 2>&1
{ $M oracle 15 32; echo "exit $?"; } > $O/oracle.txt 2>&1
echo done > $O/done.txt
