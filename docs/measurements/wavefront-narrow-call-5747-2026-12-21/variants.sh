#!/usr/bin/env bash
# Head variants with one part reverted each, built at p0 with CI's clang (one lock grant per build), then
# instructions:u on sqlite3.c for base, head and each variant (one grant per perf stat).
W=$HOME/buster-fast-bench/5669-claude
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
c=$W/inputs/corpus
V=$W/variants
rm -rf $V && mkdir -p $V
mk() {
  local name=$1 expr=$2
  mkdir -p $V/$name && cp -r $W/head/src $W/head/tools $V/$name/
  perl -0pi -e "$expr" $V/$name/src/buster/compiler/c_wavefront_lower.c
  if cmp -s $W/head/src/buster/compiler/c_wavefront_lower.c $V/$name/src/buster/compiler/c_wavefront_lower.c; then echo "$name: no change"; return 1; fi
  (cd $V/$name && $W/lock.sh timeout 600 bash -c "$CLANG -O3 -march=znver5 -fno-strict-aliasing -w -DBUSTER_WF_HOT_PAD_BYTES=0 -Isrc -c tools/wavefront/wf_cc.c -o wf_cc.o && $CLANG -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start wf_cc.o -o buster-wf-cc") || echo "$name: build failed"
}
mk v1 's/const uint32_t narrow_mask = wf_bind_fn_narrow_mask\(bv\);/const uint32_t narrow_mask = 0u;/; s/        else if \(BUSTER_UNLIKELY\(wf_ty_is_narrow_int\(rty\)\)\)\n        \{\n            ret_v = wf_call_ret_narrow_pm_cold\(eng, rty, call_dst\);\n        \}\n//'
mk v2 's/const WfBind fb = wf_bind_block_proto_cold\(eng, vid, dty, p, stmt_semi\);/const WfBind fb = wf_bind_sym(WF_SYM_FUNC, dty);/'
mk v3 's/bool gp_var = is_variadic && !wf_ty_is_float\(ret_type\) && !wf_ty_is_narrow_int\(ret_type\) &&/bool gp_var = is_variadic \&\& !wf_ty_is_float(ret_type) \&\& !wf_ty_is_bool(ret_type) \&\&/; s/(if \(wf_ty_is_float\(pt\) \|\| )wf_ty_is_narrow_int(\(pt\) \|\| wf_ty_is_i128\(pt\) \|\| wf_ty_is_ldouble\(pt\) \|\|\n                \(\(pt & BUSTER_WF_TY_STRUCT\) != 0u && \(pt & BUSTER_WF_TY_PTR_MASK\) == 0u\)\)\n            \{\n                gp_var = false;)/${1}wf_ty_is_bool${2}/'
mk v1a 's/const uint32_t narrow_mask = wf_bind_fn_narrow_mask\(bv\);/const uint32_t narrow_mask = 0u;/'
mk v1b 's/        else if \(BUSTER_UNLIKELY\(wf_ty_is_narrow_int\(rty\)\)\)\n        \{\n            ret_v = wf_call_ret_narrow_pm_cold\(eng, rty, call_dst\);\n        \}\n//'
for arm in $W/bin/base/buster-wf-cc-p0 $W/bin/head/buster-wf-cc-p0 $V/v1/buster-wf-cc $V/v1a/buster-wf-cc $V/v1b/buster-wf-cc $V/v2/buster-wf-cc $V/v3/buster-wf-cc; do
  [ -x $arm ] || continue
  printf '%s ' "$arm"
  $W/lock.sh timeout 120 taskset -c 2 perf stat -x, -r 10 -e instructions:u,branches:u $arm -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$c/sqlite $c/sqlite/sqlite3.c -o /dev/shm/5669-var.o 2>&1 | grep -E "instructions|branches" | cut -d, -f1,3 | tr '\n' ' '
  echo
done
echo VARIANTS-DONE
