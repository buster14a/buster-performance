# Reproducing the predicate comparison

Use the [inputs, tools and scripts from the branch-exit run](../wavefront-opt-6075-branch-exits-2026-12-26/REPRODUCE.md) in a fresh directory, following its setup through fetching and checking the inputs and building the common objects, Clang and GCC controls, watch and report programs. Keep the same system libraries, Clang installation, source paths for debug information and ISA settings. The changes here stand alone. Neither Buster compiler in this experiment includes the branch-exit change.

## Build and verify

```sh
cd "$W"
R2=$(realpath ../buster-performance/docs/measurements/wavefront-opt-6075-predicate-values-2026-12-26)
cp -a "$R2/kit/." kit/
B=64f3782a4e04f185cc39c6ec90ffc563e1651b24
T=88abff206a0981eecbb5809171ae309a2f522993
for a in b64 t5 r5; do
    rev=$B
    if test "$a" = t5; then rev=$T; fi
    git -C ../buster worktree add --detach "$W/$a" "$rev"
    if test "$a" = r5; then git -C r5 apply "$R2/kit/r5.patch"; fi
    (cd "$a" && mkopt "$a.opt")
    kit/build "$a" >"logs/$a.build"
done
kit/manifest b64 r5 t5 >data/programs-turn5.tsv
kit/compare kit/pred-diff.c b64 t5
for a in b64 t5; do
    ./"$a.opt" -O2 --opt-strict --opt-verify -c kit/pred-min.c -o "$a-min.o"
    objdump -dr -Mintel --no-show-raw-insn "$a-min.o"
    objdump -d -Mintel --no-show-raw-insn --disassemble=luaV_execute bin/$a.lua.0
done
```

The r5 control changes the placement of simple loops. It does not change how a condition is compiled. Keep it as a third arm for the original rotation of the program runs. For counts, use the same Callgrind, `kit/count` and `kit/classes` commands with b64 and t5. To see the IR, build the test drivers in the two worktrees and use `ir.sh` as in the other record. Run `wf_opt_b1_test --op-families --run-b2`. For the negative control build this test from t5 with both include roots pointing to b64.

## Locked Zen 5 runs

Transfer the same directories described in the common instructions, including all three sets of programs and the clang2 reference. Use your own name and issue in `kit/lock`. Run each complete command through its indicated lock, pinned to CPU 2.

```sh
mkdir -p data logs
kit/campaign 'b64 r5 t5' turn5 '0 2 4 6' '1 3 5 7'
kit/lock turn5-kernels kit/kernels turn5-kernels 'b64 r5 t5' '0 2 5 7' 2
```

Regenerate the summaries directly from the receipts with the same report binaries.

```sh
cat "$R2"/time/whole-turn5-*.tsv | ./whole-report data/turn5 b64 r5 t5
./kernel-report b64 r5 t5 < "$R2/time/turn5-kernels.tsv" > data/turn5.kernels.tsv
```

The separate Clang and GCC times come from [these matched workloads and placements](../wavefront-opt-6075-branch-exits-2026-12-26/time/p1.programs.tsv). They were not interleaved with t5. Use the b64 and t5 columns of the present run for the comparison with main.

## Gates and compiler throughput

In the t5 worktree build `wf_gates`, `wf_bench` and `wf_opt_bench` as in the common instructions. Follow the same setup for QEMU, system headers, the differential tools and YARPGen. The optional reruns use the inputs named in [yp-repeat](kit/yp-repeat), under the shared lock. The harness requires an accepted program even when the one seed is expected to be refused.

```sh
cd "$W/t5"
rungate t5 --rad-system-headers
rungate t5-more --only tsan,csmith,number,gen --rad-system-headers
rungate t5-msan --only msan,equiv --rad-system-headers
localgate checkm0 t5
rundiff t5 --jobs 1
```

Use a unique owner for the sweep. The first line of the manifest specifies the two revisions. Collect all requested repeats with the original 1% gate.

```sh
export BUSTER_SWEEP_DRIVER=buster-wf-opt
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
export BUSTER_SWEEP_BASE="$B"
build/wf_bench --sweep build build/sweep-t5 "$W/inputs" "$T"
build/wf_bench --sweep send build/sweep-t5 codex-6075-6b2f7f 'Predicate values (#6075)' https://github.com/buster14a/buster/issues/6075
build/wf_bench --sweep report build/sweep-t5
"$W/cold" build/sweep-t5/results/raw >cold.tsv 2>pads.tsv
```
