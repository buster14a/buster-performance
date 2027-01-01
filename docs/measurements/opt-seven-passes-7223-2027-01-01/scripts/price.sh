# price.sh: compile time of the tree with each pass alone, against main: 0 none, 8 turning, 16 the scan, 1 values, 2 choose, 4 hoist, 15 all
cd /home/user/buster; S=/tmp/claude-0/s/040322028272/scratchpad; rm -rf /dev/shm/pr; mkdir /dev/shm/pr; cp -r src build.sh cmake CMakeLists.txt /dev/shm/pr/ 2>/dev/null; python3 - <<'PY'
G='/dev/shm/pr/src/buster/compiler/opt/codegen.c'; s=open(G).read()
a="            const bool changed = pass == 0 ? wf_values_run("; assert s.count(a)==1
s=s.replace(a,"            const bool changed = (WF_ON >> pass & 1) == 0 ? false : pass == 0 ? wf_values_run(")
a="        const uint32_t asks = wf_values_begin(arena, &rows, &cg->mod.funcs[built]);"; assert s.count(a)==1
s=s.replace(a,"        rows.calls = NULL;\n        const uint32_t asks = WF_ON == 0 || WF_ON == 8 ? 0 : wf_values_begin(arena, &rows, &cg->mod.funcs[built]);")
open(G,'w').write(s)
E='/dev/shm/pr/src/buster/compiler/opt/x86_64/emit.c'; s=open(E).read()
a="(fn->flags & BUSTER_WF_IR_FN_ACYCLIC) != 0u ? b2->layout : wf_ke_turned(arena, fn, b2)"; assert s.count(a)==1
s=s.replace(a,"(fn->flags & BUSTER_WF_IR_FN_ACYCLIC) != 0u || (WF_ON & 8) == 0 ? b2->layout : wf_ke_turned(arena, fn, b2)"); open(E,'w').write(s)
PY
mapfile -d '' -t z < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags); cd /dev/shm/pr
for v in 0 8 16 1 2 4 15; do clang "${z[@]}" -O3 -DWF_ON=$v -fno-strict-aliasing -fsigned-char -ffp-contract=off -w -fno-pie -Isrc src/buster/app/opt.c -o $S/bin/on$v -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start & [ $v = 1 ] && wait; done; wait
[ -n "$NOTIME" ] || timeout 300 bash $S/rt/cgo.sh 40 opt-main on0 on8 on16 on1 on2 on4 on15
