#!/usr/bin/env bash
# Cumulative reverts on top of v1 (hot-path mask and result check off), built at p0 with CI's clang (one lock grant
# per build), then instructions:u on sqlite3.c (one grant per perf stat).
W=$HOME/buster-fast-bench/5669-claude
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
c=$W/inputs/corpus
V=$W/variants2
rm -rf $V && mkdir -p $V
L=src/buster/compiler/c_wavefront_lower.c
C=src/buster/compiler/c_wavefront_c17_cold.c
build() {
  (cd $V/$1 && $W/lock.sh timeout 600 bash -c "$CLANG -O3 -march=znver5 -fno-strict-aliasing -w -DBUSTER_WF_HOT_PAD_BYTES=0 -Isrc -c tools/wavefront/wf_cc.c -o wf_cc.o && $CLANG -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start wf_cc.o -o buster-wf-cc") || echo "$1: build failed"
}
ed() { # dir file expr
  cp $V/$1/$2 $V/$1/$2.prev
  perl -0pi -e "$3" $V/$1/$2
  cmp -s $V/$1/$2.prev $V/$1/$2 && echo "$1: edit made no change in $2"
  rm -f $V/$1/$2.prev
}
mkdir -p $V/w1 && cp -r $W/variants/v1/src $W/variants/v1/tools $V/w1/
ed w1 $L 's/                if \(BUSTER_UNLIKELY\(\(\(narrow_mask >> na\) & 1u\) != 0u\)\)\n                \{\n                    wf_call_arg_narrow_cold\(eng, sig_p64 >> 8, na, mf \| \(uint64_t\)br, areg\);\n                \}\n//'
ed w1 $L 's/        if \(BUSTER_UNLIKELY\(\(\(narrow_mask >> na\) & 1u\) != 0u\)\)\n        \{\n            wf_call_arg_narrow_cold\(eng, sig_p64 >> 8, na, ar\.v, areg\);\n        \}\n//'
ed w1 $L 's/        if \(BUSTER_UNLIKELY\(na < 6u && \(\(narrow_mask >> na\) & 1u\) != 0u\)\)\n        \{\n            wf_call_arg_narrow_cold\(eng, sig_idx, na, ar\.v, WF_REG_RAX\);\n        \}\n//'
ed w1 $L 's/            if \(\(\(narrow_mask >> a\) & 1u\) != 0u\)\n            \{\n                wf_call_arg_narrow_cold\(eng, sig_idx, a, av, areg\);\n            \}\n//'
cp -r $V/w1 $V/w2
ed w2 $L 's/const WfBind fb = wf_bind_block_proto_cold\(eng, vid, dty, p, stmt_semi\);/const WfBind fb = wf_bind_sym(WF_SYM_FUNC, dty);/'
ed w2 $L 's/bool gp_var = is_variadic && !wf_ty_is_float\(ret_type\) && !wf_ty_is_narrow_int\(ret_type\) &&/bool gp_var = is_variadic \&\& !wf_ty_is_float(ret_type) \&\& !wf_ty_is_bool(ret_type) \&\&/'
ed w2 $L 's/(if \(wf_ty_is_float\(pt\) \|\| )wf_ty_is_narrow_int(\(pt\) \|\| wf_ty_is_i128\(pt\) \|\| wf_ty_is_ldouble\(pt\) \|\|\n                \(\(pt & BUSTER_WF_TY_STRUCT\) != 0u && \(pt & BUSTER_WF_TY_PTR_MASK\) == 0u\)\)\n            \{\n                gp_var = false;)/${1}wf_ty_is_bool${2}/'
cp -r $V/w2 $V/w3
ed w3 $L 's/ \|\| \(i >= 6u && wf_ty_is_narrow_int\(pt\)\)//'
ed w3 $C 's/ \|\| \(i >= 6u && wf_ty_is_narrow_int\(pt\)\)//'
ed w3 $L 's/        if \(wf_ty_is_narrow_reg_param\(param_types\[i\]\)\)\n        \{\n            narrow_mask \|= UINT32_C\(1\) << i;\n        \}\n//'
cp -r $V/w3 $V/w4
ed w4 $L 's/                if \(BUSTER_UNLIKELY\(wf_ty_is_narrow_int\(rty\)\)\)\n                \{\n                    wf_emit_call_ret_narrow_cold\(eng, rty, call_dst\);\n                \}\n                else if/                if/'
ed w4 $L 's/\(plog < 2u && \(pty != aty \|\| \(av & \(BUSTER_WF_VAL_LVAL \| BUSTER_WF_VAL_IMM\)\) == 0u\)\)/(plog < 2u \&\& pty != aty)/'
ed w4 $C 's/\(has_param_ty && \(pty != aty \|\| \(wf_ty_is_narrow_int\(pty\) && \(av & \(BUSTER_WF_VAL_LVAL \| BUSTER_WF_VAL_IMM\)\) == 0u\)\)\)/(has_param_ty \&\& pty != aty)/'
ed w4 $C 's/            else if \(wf_ty_is_narrow_int\(rty\)\)\n            \{\n                wf_emit_call_ret_narrow_cold\(eng, rty, dst_reg\);\n                out_r = dst_reg;\n            \}\n//'
for d in w1 w2 w3 w4; do build $d; done
for arm in $W/bin/base/buster-wf-cc-p0 $W/variants/v1/buster-wf-cc $V/w1/buster-wf-cc $V/w2/buster-wf-cc $V/w3/buster-wf-cc $V/w4/buster-wf-cc $W/bin/head/buster-wf-cc-p0; do
  [ -x $arm ] || continue
  printf '%s ' "$arm"
  $W/lock.sh timeout 120 taskset -c 2 perf stat -x, -r 10 -e instructions:u,branches:u $arm -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c/sqlite $c/sqlite/sqlite3.c -o /dev/shm/5669-var.o 2>&1 | grep -E "instructions|branches" | cut -d, -f1,3 | tr '\n' ' '
  echo
done
echo VARIANTS2-DONE
