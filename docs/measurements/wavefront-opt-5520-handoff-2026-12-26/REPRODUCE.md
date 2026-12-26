# Reproducing the handoff experiments

Use [the common procedure](https://github.com/buster14a/buster-performance/tree/bf8ba4680a744cbab3666ad3eb03b9dc5d881d21/docs/measurements/wavefront-opt-6075-branch-exits-2026-12-26/REPRODUCE.md) for the exact tools, inputs, assembly extraction, B1 capture, gates, ISA choices, linker flags, external references, shared lock wrapper and scripts. Use a fresh working directory with `W` exported as in that procedure. Copy this record's `kit` over the common kit. Use your own identity, title and issue link with the lock on the shared machine. Use one lock per run and CPU 2. Split a long paired comparison at layout boundaries to keep the shared host available. Each recorded time file has a corresponding locked run in [time](time) or [compiler](compiler). The measurements exclude lock waits.

## Source and inputs

Use the manifest's base and compiler revisions for a timing reproduction, and the branch tip from [the index](README.md) to continue development. Run the tests on the tip, including the later equivalence fixes for N6. The prototypes are independent patches. Each applies with `git apply -p1` from its base, without other patches. I checked every patch with `git apply --check`.

| Names | Source in buster |
|---|---|
| b7b, K1/K3–K6, W6–W10, Z1/Z2, S4, D1, A2/A3/A5 | `7b7c81d0a91fcd162c4428dadeed119c34592afe` |
| ba4, R6–R15, E1/E2, G1–G7, J1q and JM | `a4b60ac0fd49a2683be47e66b524fc857cc36589` |
| b4f and Q1 | `4f7314b1d58183e39dea8ea8f44f9f94d55a90c7` |
| owner baseline, H7/H8 | `4ad400bddbd167ae3498ab29fe6205fb33889a3e` in buster#6485 |

The PMU harnesses in [kit/b2kit](kit/b2kit) use and adapt the [two-pass liveness experiment](https://github.com/buster14a/buster-performance/tree/ad0eab5559426ac6d3959ccfb5cc734a762a3de7/docs/measurements/wavefront-opt-5692-two-pass-2026-12-26). `livecheck.c` also compares writes and use counts. The five `issue6065-*.c` reproducers are David Gonzalez Martin's examples from [buster#6065](https://github.com/buster14a/buster/issues/6065). `late-labels.c` extends the Buster late refusal fixture. The tests, compiler drivers and assembly all derive from the indicated Buster revisions and the pinned inputs in the common procedure.

For example, build and verify R12 from the shared input setup using Bash.

```bash
cd "$W"
R=$(realpath ../buster-performance/docs/measurements/wavefront-opt-5520-handoff-2026-12-26)
cp -a "$R/kit/." kit/
git -C ../buster worktree add --detach "$W/r12" a4b60ac0fd49a2683be47e66b524fc857cc36589
git -C r12 apply "$R/kit/r12.patch"
(cd r12 && mkopt r12.opt)
kit/build r12
kit/oracles 'clang2 r12' rad link al t2 zl bz st arithmetic calls closures strings tables
```

## Generate or check the runtime results

After building the other arms and transferring the common files, binaries and scripts, use the commands recorded on the first lines of the locked logs. In particular `kit/campaign` locks each interleaved comparison separately. For example, on the 9700X, with the run directory populated as for the original record

```bash
kit/campaign 'b7b s4 d1 m5' pick '0 2 4 6' '1 3 5 7'
kit/campaign 'b7b a2 a3' addrs '0 2 4 6' '1 3 5 7'
kit/lock whole-f6 kit/whole whole-f6 'b7b f6' '0 1 2 3 4 5 6 7' 4 st arithmetic calls closures strings tables bz zl rad link
kit/lock kernels-f6-0246 kit/kernels kernels-f6-0246 'b7b f6 clang2 gcc2 clang3 gcc3' '0 2 4 6' 4
kit/lock kernels-f6-1357 kit/kernels kernels-f6-1357 'b7b f6 clang2 gcc2 clang3 gcc3' '1 3 5 7' 4
```

For the additional stream counters the matching `kit/stream-events` runs use 131,072 calls. The separate short-size series uses `kit/size-trial`. Use `kit/offset-input` on the listed arms to generate `data/offset.inc` from the exact program bytes. It rejects text relocations in those bodies. Compile `kit/offset-loop.c` with `clang -std=c17 -O2 -Wall -Wextra -Werror -I data` before transferring. Run via `kit/lock` as recorded in `offset10.log` and `offset14.log`. The two sets of arms are `ba4 r6 r7 r8 r9 r10 r11` and `ba4 r12 r13 r14 r15 e2`.

Rebuild the summary tables locally from the committed samples.

```bash
mkdir -p data
for t in whole-report kernel-wide kernel-three label-report frame-extra read-offset; do
    clang -std=c17 -O2 -Wall -Wextra -Werror "$R/kit/$t.c" -lm -o "$t"
done
cat "$R"/time/whole-pick-*.tsv | ./whole-report data/pick b7b s4 d1 m5
cat "$R"/time/whole-addrs-*.tsv | ./whole-report data/addrs b7b a2 a3
./whole-report data/f6 b7b f6 <"$R/time/whole-f6.tsv"
cat "$R"/time/kernels-f6-*.tsv | ./kernel-wide b7b f6 clang2 gcc2 clang3 gcc3 > data/f6.kernels.tsv
cat "$R"/time/kernels-lines-*.tsv | ./kernel-three ba4 r6 r7 r8 r9 r10 r11 > data/lines.kernels.tsv
./label-report data/label-first ba4 m5 j1q jm a5 clang2 gcc2 clang3 gcc3 <"$R/time/label-first.tsv"
cat "$R"/time/frame-{layout3,many}.tsv | ./frame-extra >data/frame-extra.tsv 2>data/frame-extra-all.tsv
for t in offset10 offset14; do
    ./read-offset <"$R/time/$t-raw.tsv" >"data/$t.tsv" 2>"data/$t-all.tsv"
done
```

## Stage checks

Generate the three input dumps from the common B1 setup with `kit/b2kit/ir.sh` and check their hashes against the stage logs. Work from a copy of `kit/b2kit` containing the three `.wfir` files, a `log` directory, and symlinks `base`, `w9` etc. pointing to the appropriate source trees. For each arm use `bash build.sh ARM`, `bash verify.sh ARM` and `bash livecheck.sh base ARM` after building the baseline. Verify compares all machine rows. In a separate run directory with the dumps, three pairs of executables, `bench.sh` and `measure.c`, use the lock for `bash bench.sh w9 3`. The script makes the identical control. For match replace `--kernel live` by `--kernel match` and `45, 70, 1300` by `23, 38, 640` in the same measurement source. This times live plus match. The existing combined logs use the arm order in their first line. To regenerate two individual summaries

```bash
clang -std=c17 -O2 "$R/kit/b2kit/read.c" -lm -o read-stage
awk 'm==2{print} /^ROUND 2 elapsed/{m++}' "$R/compiler/b2/live-689.log" | ./read-stage w9 >data/w9.stats
awk 'm==1{print} /^ROUND 2 elapsed/{m++}' "$R/compiler/b2/match-456.log" | ./read-stage k5 >data/k5.stats
```

The W8 census records function, homes, blocks, writes, bypassed blocks, visits, edges, checks, activations and changes. The baseline uses 19 fields and visits at column 8. Count functions with more than 64 homes. The raw dumps are excluded.

The [B1 harness](kit/b1kit) uses `bash build.sh NAME SOURCE_TREE` in its own directory, then `WF_TREE=... kit/lock b1-a6 bash b1kit/run b7b a6 0 1 2 3 4` from the parent, with `WF_TREE` pointing to the input tree. Build `read5.c` with `-lm` and pass `b7b a6` with [the log](compiler/b1/b1-a6.log) on stdin. The [emit harness](kit/emitkit) similarly wraps only the call to `wf_opt_emit_func`. The build script checks the emitted rows locally. Use `SAVE_EMIT=1` only for verification. The local verification logs include hashes. None of these instrumented builds participates in a cold score.
