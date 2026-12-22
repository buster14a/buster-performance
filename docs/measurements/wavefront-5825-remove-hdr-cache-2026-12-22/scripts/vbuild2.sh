# Layout variants of head, and wf_pad placements of both arms. Run under exclusive.sh.
set -eu; W=$1; C=$(ls -d $HOME/.cache/buster/benchpress-clang/*/ | head -1); C=$(find -L $C -maxdepth 4 -name clang ! -type d | head -1); $C --version | head -1
P='s|^    WfHdrInoSlot ino_ht\[BUSTER_WF_HR_INO_HT\];|    uint8_t layout_pad[5120];\n&|'
E1='s|^    uint32_t warm_reset_count;|    const char* layout_pad0;\n&|'; E2='s|^    bool batch_mode;|&\n    bool layout_pad1;|'
B=src/buster/compiler/c_wavefront_base.h
for v in P E PE; do rm -rf $W/src-$v; cp -r $W/src-head $W/src-$v; done
sed -i "$P" $W/src-P/$B; sed -i -e "$E1" -e "$E2" $W/src-E/$B; sed -i -e "$P" -e "$E1" -e "$E2" $W/src-PE/$B
for v in P E PE; do diff $W/src-head/$B $W/src-$v/$B | grep '^>' | sed "s/^/$v /"; done
F="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie -Isrc"
L="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
mkdir -p $W/o; for a in base head P E PE; do (cd $W/src-$a; $C $F -c tools/wavefront/wf_cc.c -o $W/o/$a.o)& done; wait
for a in P E PE; do $C $L $W/o/$a.o -o $W/bin/$a; done
for n in 0 1040 2096 3136; do (cd $W/src-head; $C -O2 -march=znver5 -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $W/o/pad$n.o); for a in base head; do $C $L $W/o/pad$n.o $W/o/$a.o -o $W/bin/$a-p$n; done; done
cmp $W/bin/base $W/bin/base-p0 || true; for f in $W/bin/*; do echo "$(basename $f) $(nm $f | grep -E ' wf_(hdr_apply_replay_cold|hdr_try_match_cold|eval_expr)$' | tr '\n' ' ')"; done
