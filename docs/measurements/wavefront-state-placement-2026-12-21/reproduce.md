# Reproducing the censuses

Everything runs in a directory `$W` that holds the tools as `$W/tool/` and the scripts beside them. The corpus is the
pinned `preprocessor-391e729af658` (`tools/ci/fetch-corpus.sh` in `buster`), at
`/var/lib/buster-9700x/corpora/preprocessor-391e729af658`. Needs clang 23, llvm-objdump, gdb, python3 with capstone
5, numpy and pandas, and a CPU with the AVX-512 set `host_isa.h` names.

```sh
# baseline, in a buster checkout at da64b94
B="clang -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c"
$B -o $W/wf-cc

# variants: copy the tree, apply patches/ipra-trampoline.diff, then
#   ipra          no further change
#   none          patches/blunt-preserve-none.diff
#   most          the same with preserve_most for preserve_none
#   cut           python3 tool/mark.py src/buster/compiler patches/selected-by-cut.txt
#                 (the list is results/base-sqlite3.select.txt, written by tool/ipa.py from sqlite3.c's census)
#   cut-v1        python3 tool/mark.py src/buster/compiler patches/selected-by-cut-v1.txt, with mark.py's
#                 pattern before it accepted `static __attribute__((noinline))` (171 of the 191 marked); the list
#                 came from tool/ipa_v1.py on shell.c's census
#   callees-most  the mark.py copy that writes preserve_most, on wf_eval_expr's seven C-convention callees:
#                 wf_eval_direct_call_hot wf_expr_postfix_slow_io_cold wf_expr_binop_io_cold
#                 wf_expr_sc_push_io_cold wf_expr_sc_reduce_io_cold wf_expr_rare_atom_warm wf_leaf_warm
$B -mllvm -enable-ipra -o $W/wf-cc-NAME

# tracer, tables, one census
clang -O2 -o $W/step3 tool/step.c -lm
python3 tool/prep.py wf-cc wf-cc2.tab wf-cc2.txt
./run_units3.sh vfprintf 0          # writes out3_vfprintf.bin; checks the object against an unstepped compile
./trace_variant.sh NAME vfprintf 0  # the same for wf-cc-NAME
./summarize.sh base-vfprintf wf-cc2.tab wf-cc2.txt out3_vfprintf.bin
```

`run_units.sh` is the earlier tracer build without the provenance array (`out2_*.bin`); `sqlite3.c`'s totals, engine
fields and save placement come from it, its stack-load causes from the `out3` run. `engine_layout.txt` is
`gdb -batch -ex 'set max-value-size unlimited' -ex 'ptype /o struct WfEngine' wf-cc`. Section sizes are
`size -A` of the same sources compiled with `-c`.

In the scratch builds the files are named `wf-cc-v3` (`none`), `wf-cc-v4` (`cut-v1`), `wf-cc-v5` (`cut`),
`wf-cc-v6` (`callees-most`) and `wf-cc-v7` (`most`); the censuses `out3_v5_*.bin` are `cut`'s.

The save analysis on one census, with the occupancy table and one function's calls:

```sh
python3 tool/ipa.py wf-cc2.tab wf-cc2.txt out3_sqlite3.bin results/base-sqlite3 --occupancy --callees=wf_eval_expr
```
