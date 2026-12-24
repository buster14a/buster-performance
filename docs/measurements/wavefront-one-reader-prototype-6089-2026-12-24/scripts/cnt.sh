#!/bin/bash
# cnt.sh: a counting build of the prototype, on SQLite and RAD
S=/tmp/claude-0/s/895168080754/scratchpad; cd $S/proto; f=src/buster/compiler/c_wavefront_opt.c; cp $f $S/opt-keep.c
python3 - <<'P'
p='src/buster/compiler/c_wavefront_opt.c'; t=open(p).read()
t=t.replace('static void wf_opt_swap_name_cold(WfEngine* eng, WfOptNameLog* e)\n{\n','static uint32_t cnt_swaps, cnt_structs, cnt_moves;\nstatic void wf_opt_swap_name_cold(WfEngine* eng, WfOptNameLog* e)\n{\n    cnt_swaps += 1u; cnt_structs += (e->id & BUSTER_WF_OPT_NAME_STRUCT) != 0u;\n',1)
t=t.replace('        was = s->name_at;\n','        was = s->name_at;\n        cnt_moves += was != to;\n',1)
t=t.replace('        // Finalize capture telemetry stats (Opt-1.2).\n','        if (getenv("CNT") != NULL) { uint32_t st = 0u; for (uint32_t i = 0u; i < s->name_count; i += 1u) { st += (s->name_log[i].id & BUSTER_WF_OPT_NAME_STRUCT) != 0u; if (getenv("CNT")[0] == \'v\' && (s->name_log[i].id & BUSTER_WF_OPT_NAME_STRUCT) == 0u) fprintf(stderr, "name %.*s\\n", (int)eng->ident_str_len[s->name_log[i].id], (const char*)wf_ident_ptr(eng, s->name_log[i].id)); } fprintf(stderr, "functions %u, log %u (%u structs), exchanges %u (%u structs) in %u moves\\n", s->fn_count, s->name_count, st, cnt_swaps, cnt_structs, cnt_moves); }\n        // Finalize capture telemetry stats (Opt-1.2).\n',1)
open(p,'w').write(t)
P
$S/tools/build1.sh $S/proto $S/bin/pr/wf-opt-cnt tools/wavefront/wf_opt_cc.c 2>&1 | grep -E "error" -A3 | head; cp $S/opt-keep.c $f
R=/home/user/buster-performance/docs/measurements/wavefront-one-front-end-6089-2026-12-23/scripts; T=$S/rad; F=/home/user/buster/build/one-reader/corpus3/sqlite/sqlite3.c
CNT=1 $S/bin/pr/wf-opt-cnt -O2 -w -c $F -o /dev/null 2>&1 | tail -1; CNT=1 bash $R/rad.sh $T/raddebugger $T/clanginc $S/cs/cnt $S/bin/pr/wf-opt-cnt > /dev/null; tail -qn1 $S/cs/cnt/*.log
