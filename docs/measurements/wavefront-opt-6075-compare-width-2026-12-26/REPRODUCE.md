# Reproducing the narrow comparisons

Follow the [common procedure](../wavefront-opt-6075-branch-exits-2026-12-26/REPRODUCE.md) in a fresh directory through the inputs, shared objects, Clang and GCC reference builds, scripts and report binaries. Keep the system libraries, compiler revisions, ISA, floating-point options, debug paths and CPU the same. In particular use `-ffp-contract=off`, x86-64-v4 for the loop suites, x86-64-v3 for SQLite, Lua, bzip2 and zlib, and x86-64 with cx16 and `-fno-strict-aliasing` for the two RAD programs. Keep the same link libraries within each comparison.

```sh
cd "$W"
REC=$(realpath ../buster-performance/docs/measurements/wavefront-opt-6075-compare-width-2026-12-26)
cp -a "$REC/kit/." kit/
B=4f7314b1d58183e39dea8ea8f44f9f94d55a90c7
C=8bb2f530eb14941b8969744ebb588a0abb2f2728
T=ee112e521a11ca90b110770c99a49cc839d6860a
OLD=64f3782a4e04f185cc39c6ec90ffc563e1651b24
for a in b4f n6 b64 n1 n4 n5 m3 f4; do
    rev=$OLD
    case "$a" in b4f) rev=$B;; n6) rev=$T;; esac
    git -C ../buster worktree add --detach "$W/$a" "$rev"
    if test -f "$REC/kit/$a.patch"; then git -C "$a" apply "$REC/kit/$a.patch"; fi
    (cd "$a" && mkopt "$a.opt")
    kit/build "$a" >"logs/$a.build"
done
kit/compare kit/narrow.c b4f n6
kit/text-manifest b64 b4f n1 n6 > data/text.tsv
kit/body-manifest b4f n6 > data/bodies.tsv
kit/lua-pad b4f n6
kit/lut-pads > logs/n-pads
clang -std=c17 -O2 kit/kernel-wide.c -lm -o kernel-wide
clang -std=c17 -O2 kit/lua-extra.c -lm -o lua-extra
```

C is the compiler change. T adds only checker and test changes. Use `nm -S` and `objdump -d -Mintel --no-show-raw-insn --disassemble=mainGtU` on each `bin/ARM.bz.0`, likewise `longest_match` on zlib and `plain_matmul_f64` on track two at layout 1. Use the common `kit/count` and `kit/classes` procedure for instrumented execution counts. For B1 and B2 use the common module dump procedure. For the structural negative control build T's `wf_opt_b1_test.c` using B's include roots and run `--op-families --run-b2`. For the checker unit test use `kit/eqproof.c` as the translation unit with the includes for T and address and undefined behavior sanitizers. To see the original failure first use B's checker sources with just T's `wf_equiv_test.c` in the same include directory.

## CPU 2 on the 9700X

Transfer the common inputs, watch program, scripts, reference binaries, these arms and `nplaces` to a new run directory. Set your own identity and link in `kit/lock`. Each command takes the shared lock for a run. The two other kernel prototypes and the two wider comparison experiments retain the original timing order.

```sh
mkdir -p data logs
kit/campaign 'b64 n1 n4 n5' width-all '0 2 4 6' '1 3 5 7'
kit/lock lua-confirm bash kit/lua-confirm
arms='b4f n6 m3 f4 clang2 gcc2 clang3 gcc3'
kit/lock kernels-wmf kit/kernels kernels-wmf "$arms" '0 1 2 3 4 5' 4
kit/lock kernels-wmf2 kit/kernels kernels-wmf2 "$arms" '6 7' 4
kit/lock n-places kit/n-places
```

The first recorded kernel hold was cut short. The summary uses only its first six complete placements. Both original files are included. Rebuild the tables locally with

```sh
cat "$REC"/time/whole-width-all-*.tsv | ./whole-report data/width b64 n1 n4 n5
cat "$REC"/time/lua-{layout4,many}.tsv | ./lua-extra >data/lua-extra.tsv 2>data/lua-extra-all.tsv
{ awk '$2<6' "$REC/time/kernels-wmf.tsv"; cat "$REC/time/kernels-wmf2.tsv"; } |
    ./kernel-wide b4f n6 m3 f4 clang2 gcc2 clang3 gcc3 > data/wmf.kernels.tsv
```

Use [the reference run](../wavefront-opt-6075-branch-exits-2026-12-26/time/p1.programs.tsv) for vendor times. To reproduce the two SQLite proofs, build `tools/wavefront/wf_equiv.c` once for B and once for T and use the same n6 compiler. Repeat for `sqlite3BtreeCount`.

```sh
u=$W/inputs/corpus/sqlite
localgate build/wf_equiv --clang "$(command -v clang)" --opt "$W/n6.opt" --steps 300000 --function sqlite3BtreeNext "$u/sqlite3.c" -- -DSQLITE_THREADSAFE=0 -I"$u"
```

Run the extra seed checks with the supplied `kit/yp-repeat` under `kit/lock` with `n6 1018 86 108 979 1003 1391` after transferring the differential tools and YARPGen. For the local replay of 1018, use the saved O2 executable and link O3.o with `clang -no-pie O3.o -lm -o yp3`. Run each with `timeout -k 2 45` and compare to clang.out and san.out in the same directory.

## Gates and compiler throughput

In the candidate worktree build `wf_gates`, `wf_bench` and `wf_opt_bench` as in the common procedure. Use the same QEMU, system headers, tool paths and differential setup.

```sh
cd "$W/n6"
rungate n6 --rad-system-headers
rungate n6-more --only tsan,csmith,number,gen --rad-system-headers
rungate n6-msan --only msan,equiv --rad-system-headers
localgate checkm0 n6
rundiff n6 --jobs 1
```

Use the official sweep with a unique owner. Its first manifest line identifies the revisions. Keep the controls, eight placements and the original 1% gate. Revisit `report` while it returns 3. Exit 1 indicates a failure.

```sh
export BUSTER_SWEEP_DRIVER=buster-wf-opt
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
export BUSTER_SWEEP_BASE="$B"
build/wf_bench --sweep build build/sweep-n6 "$W/inputs" "$C"
build/wf_bench --sweep send build/sweep-n6 codex-6075-6b2f7f 'Compare narrow integers (#6075)' https://github.com/buster14a/buster/issues/6075
build/wf_bench --sweep report build/sweep-n6
"$W/cold" build/sweep-n6/results/raw >cold.tsv 2>pads.tsv
```

Rebuild [the supplementary placement table](time/nplace.tsv) with

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror "$REC/kit/n-places-read.c" -lm -o nread
./nread <"$REC/time/n-places.tsv" >nplace.tsv 2>nplace-all.tsv
```
