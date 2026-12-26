# Reproducing the branch-exit measurements

## Inputs and tools

Use clean sibling directories `buster`, `buster-performance` and `wfwork`, with Bash, Debian 13, the Buster CI Clang 23.1.4 toolchain at revision 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5 first on PATH, GCC 14.2.0 and GNU binutils 2.44. The optimizer host requires Zen 5 features. [Clang, GCC, input and harness details](checks/common), [tool hashes](checks/tools), [file digests](checks/inputs) and [additional Debian packages](checks/packages) identify the environment. The build host was a 4-CPU quota Cloud EPYC VM. None of its elapsed times are performance evidence. A native workstation with installed dependencies can use an executable called `localgate` containing `#!/bin/bash` and `exec "$@"`. Here that command exposed the installed headers and libraries through a read-only mount and provided executable shared memory.

```sh
cd wfwork
export W=$PWD
R=../buster-performance/docs/measurements/wavefront-opt-6075-branch-exits-2026-12-26
cp -a "$R/kit" .
export PATH="$W/kit:$PATH"
mkdir -p logs data probe obj apt/root/usr
tr '\n' '\0' <kit/flags.txt >flags
ln -s kit/optcheck optcheck
B=1ddb37edc713020b4f1896cc5f138817dfd163ff
P=f61b4e865b590fbbd3dd2dcfac12bba8445adfe8
git -C ../buster worktree add --detach "$W/base" "$B"
git -C ../buster worktree add --detach "$W/p1" "$P"
(cd base && mkopt main.opt)
(cd p1 && mkopt p1.opt)
clang -O2 p1/tools/ci/fetch-pinned.c -o fetch-pinned
./fetch-pinned wavefront "$W/inputs"
cp -r p1/tests/wavefront/{opt_bench,lua} .
curl -fLsS https://raw.githubusercontent.com/sqlite/sqlite/version-3.53.2/test/speedtest1.c -o speedtest1.c
curl -fLsS https://zlib.net/fossils/zlib-1.3.1.tar.gz -o zl.tar.gz
curl -fLsS https://sourceware.org/pub/bzip2/bzip2-1.0.8.tar.gz -o bz.tar.gz
tar -xzf zl.tar.gz
tar -xzf bz.tar.gz
grep -E '  (speedtest1.c|zl.tar.gz|bz.tar.gz)$' "$R/checks/common" | sha256sum -c -
sha256sum -c "$R/checks/inputs"
```

Pinned inputs include `preprocessor-391e729af658` with SQLite 3.53.2, Lua 5.4.8 and RAD 5b0d5f67a46af5fffa52322e95a116dabf393103. For the RAD program builds provide the Debian GUI header tree in `apt/root/usr/include` by extracting the development packages in [packages](checks/packages) with `dpkg-deb -x`. The gates can instead use the system installations. Use the same include tree for every arm. The command `kit/common` uses Buster's `wf_pad.c`, unmodified benchmark harnesses, the SQLite source for deterministic compression inputs, one common debug ELF and the [existing 241-object COFF generator](../wavefront-inline-programs-6090-2026-12-24/scripts/coff-objects.py) from buster-performance at 9bb706fa8c912aa841000c19a8e234d4695d6ba6. It invokes Clang to make the COFF inputs once. Debug paths, date macros and compiler locations can change binary hashes between reproductions. All arms in a run must use identical inputs and output paths.

```sh
kit/common
arms='main p1 clang2 gcc2 clang3 gcc3'
for a in $arms; do kit/build "$a" >"logs/$a.build"; done
kit/manifest $arms >data/programs-p1.tsv
clang -std=c17 -O2 -Wall -Wextra -Werror kit/watch.c -o watch
for f in whole-report kernel-report cold insn; do
    clang -std=c17 -O2 -Wall -Wextra -Werror "kit/$f.c" -o "$f" -lm
done
kit/test-diff p1
```

Every tested unit is compiled into an independent object with `-std=gnu17 -ffp-contract=off -fno-pie`, plus `--opt-strict --opt-verify` for Buster. See [build](kit/build) for the full options. The Clang link driver and system libraries are common. Lua uses the same fixed hash seed in every build. The runtime arms deliberately use the driver outside the sweep. The sweep builds its own copies.

## Locked Zen 5 runs

Transfer the resulting `bin/`, `common/`, `coff/`, `lua/`, `kit/`, `main.opt`, `p1.opt` and `watch` into a unique directory below `~/buster-fast-bench` on benchpress. Use your own `EXCLUSIVE_OWNER`, title and link in [lock](kit/lock). There is one shared lock per paired run, a two-minute limit and an affinity check in [watch.c](kit/watch.c). Names of unrelated holders are omitted from submitted logs. Metadata at the beginning and end is retained. The official sweep acquires its own locks.

```sh
mkdir -p data logs
arms='main p1 clang2 gcc2 clang3 gcc3'
kit/campaign "$arms" p1 '0 4' '1 5' '2 6' '3 7'
kit/lock p1-kernels kit/kernels p1-kernels "$arms" '0 2 5 7' 2
kit/lock paired-p1 kit/driver p1
WF_PROFILE_ARMS='clang2 main gcc2 p1' kit/lock profiles kit/runner profile st arithmetic calls closures strings tables bz zl rad link
```

The last line combines the per-program sampling commands. The data here came from several runs with the same period and commands, including a separate shared-path link run. The records are `profile/*.log`, with event attributes, answer hashes and histograms in that directory. The initial failed link path comparison is retained. [driver](kit/driver) makes a fresh executable copy of main as `rebase.opt` and [compile-profile](kit/compile-profile) performs nine whole compiles per event group and samples symbols over 20 further fresh compiles per event. Compiler samples are attributed to the driver process by name. Stage bins in the write-up are the sum of symbol counts with each indicated prefix divided by the total, times the uninstrumented user cycles per token from the first perf group.

[runner](kit/runner) specifies each command. The ten workloads are SQLite `--size 25 --verify --testset main`, five Lua scripts, bzip2 and minigzip compressing the first 1.5 MiB and 4 MiB of sqlite3.c respectively, RAD's single-threaded ELF-to-RDI conversion and its single-worker COFF link. [whole](kit/whole) checks an independent Clang answer after every timed invocation. The reference compressed streams also have to decompress to the inputs. The kernel driver compares every array digest to check mode, runs the legality and guard checks for each build and compares the Track 2 fixed-work digests across builds.

The raw program TSV columns are arm, workload, layout, round, wall ns, user and system µs, voluntary and involuntary context switches, then four triples of count, enabled ns and running ns for cycles, instructions, branches and misses in user mode. Each counter starts on exec and must have at least 99.5% coverage. Wall time runs from releasing the child through wait4, including exec. Round order rotates by workload and placement and reverses on odd rounds. Full reports can be regenerated from this record alone with the C utilities built above.

```sh
cat "$R"/time/whole-p1-*.tsv | ./whole-report data/p1 main p1 clang2 gcc2 clang3 gcc3
./kernel-report main p1 clang2 gcc2 clang3 gcc3 < "$R/time/p1-kernels.tsv" > data/p1.kernels.tsv
for s in programs relative layouts kernels; do cmp "data/p1.$s.tsv" "$R/time/p1.$s.tsv"; done
./cold "$R/sweep/raw" >data/cold.tsv 2>data/pads.tsv
```

## Diagnostics and gates

Run the following on the build host with Valgrind 3.24.0 and compare each `.ans` to clang2's for the same workload.

```sh
for a in main p1 clang2 gcc2; do
    kit/count "$a" st bz zl rad arithmetic calls closures strings tables
done
kit/classes
./insn cg/main.zl.cg cg/main.zl.asm 1700000
objdump -d -Mintel --no-show-raw-insn --disassemble=longest_match bin/main.zl.0
```

The numeric option emits PC counts at and above the threshold. For SQLite, Lua arithmetic and RAD these thresholds are 5,000,000, 3,500,000 and 3,900,000. The class counts in [counts](counts) join non-PIE disassembly to Callgrind instruction costs, leaving out inclusive call records. The `summary` row includes libraries, the `exe` row covers the application. Adjacent instruction counts are shape estimates, not a proof of def-use. Stack-source and stack-destination counts classify rbp/rsp addressing and omit LEA. They do not measure allocator spills. Callgrind is only for counts. Zen 5 timings use native execution.

```sh
cd "$W/p1"
mkdir -p build
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o build/wf_bench -lm
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_opt_bench.c -o build/wf_opt_bench -lm
rungate p1 --rad-system-headers
rungate p1-more --only tsan,csmith,number,gen --rad-system-headers
rungate p1-msan --only msan,equiv --rad-system-headers
localgate checkm0 main
localgate checkm0 p1
```

With a working libGL setup and no competing build the first gate covers the complete default set. The actual retries used `--only rad,skip,objcheck,opt,san,cxx,calls` and then `--only san,cxx,calls`. See [the gate log directory](checks). The standalone YARPGen commands are [rundiff](kit/rundiff), [diff-one](kit/diff-one), [yp-limits](kit/yp-limits) and [ypcheck](kit/ypcheck). Use the optimizer guide's YARPGen commit 1adb290f453505838f3aa33dc571f292b0c1810f built into `$W/yp/build/yarpgen`, and the same release `wf_opt_diff`, `buster-wf-cc`, `wf_objcheck` under `$W/wf-opt-diff-tools/`. The locked 86–108 interval uses a copy of `tests/wavefront/opt_exec/yarpgen_known.tsv` in the campaign root.

For B1 counts run [mkb1](kit/mkb1) from the worktree to create `$W/ir/ARM/wf_opt_b1_test` in a fresh directory, then run `localgate ir.sh "$W/ir/ARM"`. The control used 64f3782a4e04f185cc39c6ec90ffc563e1651b24. At that revision also compile `tools/wavefront/wf_opt_b2_test.c` using [the prior B2 build script](../wavefront-opt-5692-two-pass-2026-12-26/build.sh) at pad 0. Run the same `base-0 --dump FILE.wfir --verify` on each dump. The companion control `buster-wf --census --no-write -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$W/inputs/corpus/sqlite" "$W/inputs/corpus/sqlite/sqlite3.c"` used Clang's resource include directory via `-isystem`.

## Fresh, standalone -O2 object sweep

At the candidate worktree with the recorded base selected, use the unmodified official harness. Change the owner for a new session. Its `send` command starts the measurements on benchpress. Revisit `report` until it no longer returns 3. A final exit of 1 is a gate failure.

```sh
export BUSTER_SWEEP_DRIVER=buster-wf-opt
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
export BUSTER_SWEEP_BASE=1ddb37edc713020b4f1896cc5f138817dfd163ff
build/wf_bench --sweep build build/sweep-p1 "$W/inputs" "$P"
build/wf_bench --sweep send build/sweep-p1 codex-6075-6b2f7f 'Short-circuit exits (#6075)' https://github.com/buster14a/buster/issues/6075
build/wf_bench --sweep report build/sweep-p1
```

The verifier and counters are off in the throughput run. The full front end and optimizer are on. Each sample starts a new single-threaded process and writes ordinary standalone objects. There is no reuse from a previous invocation. “Cold” here means compiler state, with normal warmed OS caches. The official harness validates the driver placements, manifest and input hashes. It takes the after-itself median over 25 rounds for each copy and label in the order main, head, head, main. At any pad over 1.01 the second pass with eight copies per build decides. The separate [cold.c](kit/cold.c) only summarizes those raw observations. Its absolute times average the two labels' copy medians and then the eight pads. Each speedup is the reciprocal of the mean pad ratio. The official report is the gate.
