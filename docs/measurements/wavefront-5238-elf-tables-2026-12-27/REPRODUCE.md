# Reproducing the first candidate comparison

Use the [baseline setup](METHOD.md) and its pinned inputs, Clang and flags. Run all measurements
on benchpress. The scripts use an exclusive grant per line of a plan file. The standard sweep
controller takes its own grants. Substitute your own owner, title and link for every replay.

## Sources and drivers

The only compiler file in the patch is `src/buster/compiler/encode.c`. I built the patch in a
second detached worktree on the measurement host, with the change staged. Consequently the
base and head production build logs both print the baseline commit. The tree from `git write-tree`
on the measurement host is the head tree below. The sweep builds directly from the two
commits. The diagnostics use separate worktrees and do not enter either production build.

```sh
base=44984253b78fc8c52df1d770e010955903999858
head=7c257cc580ce3e6d83568a3b84174d7b3c8df053
tree=5e80db9278738ea30ed61b58ba70de575f1fd97d
test "$(git -C base rev-parse HEAD)" = "$base"
test "$(git -C base rev-parse "$head^{tree}")" = "$tree"
git -C base diff --binary "$base" "$head" >scripts/change.patch
git -C base worktree add --detach ../head "$base"
git -C head apply --index ../scripts/change.patch
git -C head diff --exit-code
test "$(git -C head write-tree)" = "$tree"
```

On the build machine, build the additional diagnostics from the same revisions. The
boundary probe on the candidate changes the same files as the initial probe. The loop
probe brackets the unmodified table writer on both arms. `-C1` allows a changed line of
context before the include in the candidate. See the [binary hashes](logs/head-diagnostics.sha256).
The Cloud build machine and benchpress have different static libraries. Compare production
binaries for one build environment at a time. Only benchpress supplies timings.

```sh
git -C base worktree add --detach ../experiments-head "$head"
git -C experiments-head apply ../scripts/head-probe.patch
cp scripts/elf_probe.h experiments-head/src/buster/compiler/
scripts/build-drivers experiments-head head-probe buster-cc buster-wf
for side in base head; do
    rev=$base
    if test "$side" = head; then rev=$head; fi
    git -C base worktree add --detach "../pulse-$side" "$rev"
    git -C "pulse-$side" apply -C1 ../scripts/pulse.patch
    cp scripts/pulse.h "pulse-$side/src/buster/compiler/"
    scripts/build-drivers "pulse-$side" "$side-pulse" buster-cc
done
cc -O2 -Ibase/src scripts/units.c -o scripts/units
cc -O2 scripts/pulse-read.c -o scripts/pulse-read
scripts/guards head guard-head
scripts/guard-san head guard-san
```

Transfer the scripts, both loop drivers, the new boundary drivers, `scripts/units` and
`scripts/pulse-read` to the same private benchpress directory as the baseline. The last line of the [third tuning
plan](scripts/third.plan) builds the original buster-opt. If skipping the tuning runs, first
run `scripts/locked scripts/build-drivers base base-bin buster-opt >logs/base-opt.log 2>&1 && echo 0 >logs/base-opt.exit`.

For a clean replay with the fixed time check and separate gates, use

```sh
scripts/sequence scripts/head.plan
scripts/sequence scripts/finish.plan
scripts/sequence scripts/command.plan
```

The [production check](scripts/validate) compares undefined symbols and runs
[parity](scripts/parity) on the same inputs and headers on both sides. [units.c](scripts/units.c)
uses the pinned corpus table and checks its hashes. Every input produces one nonempty object.
For lnk, which uses `__TIME__`, both compiles must fit in the same wall-clock second.
Compare sorted SHA-256 lists and run a recursive byte comparison. The hashes retained here
are the first arm's after both checks. A different timestamp can change lnk between runs.

The [first attempt](logs/head-production.log) built all three drivers and compared their
undefined symbols, then [the original timing check](scripts/units-first.c) reported a second
boundary on lnk. That attempt stopped before comparing objects. I changed the check to
start 100 ms into a new second and to use CLOCK_REALTIME for both readings, and recorded
both timestamps. I started [the remainder](scripts/remainder.plan) on the same executables.
The [default gate](logs/head-gates.log) passed the first eleven gates before the
wrapper's 120 s timeout during `san`. The [standalone sanitizer gate](logs/head-san.log)
printed ALL PASS after 72.42 s, then my wrapper failed to remove a temporary directory
that `wf_gates` had already removed. I fixed the cleanup and [continued](scripts/last.plan)
at `cxx,calls`. The [clean replay plan](scripts/finish.plan) includes both the sanitizer
gate and this continuation, with the second raddbg set last. Use it once and skip the
recovery plans. It gives the single sanitizer gate 240 s including its builds. All paired
measurements keep a 120 s limit. The `early` option selects just the first eleven gates.

The [gate script](scripts/gates) selects the default vector gates, the v3 build and
`host_diff`, and the optional sanitizer gates. The [stage script](scripts/stages)
alternates which side runs first. [command](scripts/command) runs fresh processes under
`perf stat`, using the same single-unit flags and reusing a tmpfs destination per unit.
It checks the time each event ran. From the build machine after collecting the logs and
the stages, confirm, parity, final, energy and command directories, run

```sh
cc -std=c17 -O2 -Wall -Wextra -Werror scripts/summarize.c -o scripts/summarize
cc -std=c17 -O2 -Wall -Wextra -Werror scripts/pairs.c -o scripts/pairs
cc -std=c17 -O2 -Wall -Wextra -Werror scripts/auxiliary.c -o scripts/auxiliary
scripts/summarize stages 9 raddbg sqlite3 radbin lnk >stages.tsv
scripts/summarize confirm 15 raddbg >confirm.tsv
scripts/pairs stages confirm >pairs.tsv
scripts/auxiliary command raddbg sqlite3 radbin lnk >command.tsv
scripts/auxiliary energy >pulse.tsv
```

The [loop probe](scripts/pulse.patch) repeats the end of the writer on one fixed input
and reuses its output space. The [counter code](scripts/pulse.h) checks for an unmapped
output without extra sections or initializers. It runs the preceding frame measurement
for 150 ms before starting. The four intervals cover one invocation, the next 64, then
1,984 and 2,048. Each [reading](scripts/pulse-read.c) is per invocation. Package energy
uses the local power PMU, whose type, package CPU, event and units are captured in the
[run log](logs/head-pulse.log). A negative value means the counter could not be opened.
The RAPL update interval can exceed a single invocation. Treat the long intervals as a
check for sustained slowdown or a power cost, and use the fresh processes for compile time.
The loop excludes folding and includes the tail after emitting relocations.

## Additional alignment and prefetch trials

The [patch](scripts/lines.patch) for this comparison starts at the instrumented head.
Use a fresh directory named `experiments` for [build-lines](scripts/build-lines).
If it is already in use for the earlier trials, make a separate work directory for
this step. Use absolute paths to the base checkout and scripts as needed.

```sh
mkdir -p logs
git -C base worktree add --detach ../experiments "$head"
git -C experiments apply ../scripts/head-probe.patch
cp scripts/elf_probe.h experiments/src/buster/compiler/
git -C experiments apply ../scripts/lines.patch
scripts/build-lines scripts/lines.variants
cc -std=c17 -O2 -Wall -Wextra -Werror scripts/warm.c -o scripts/warm
```

Transfer both drivers in each variant directory and the two scripts `heat` and
`fourth.plan` to the benchpress work directory. There run `scripts/sequence scripts/fourth.plan`.
Collect the `fourth` directory and logs. Back on the build machine, run

```sh
for key in raddbg sqlite3; do
    scripts/compare fourth "$key" >"fourth-$key.txt"
    arms=$(awk -v k="$key" '$4==k {for (i=6;i<=NF;i++) print $i}' scripts/fourth.plan)
    scripts/warm fourth "$key" $arms >"warm-$key.tsv"
done
```

The [folding trials](scripts/early.patch) use a separate patch starting at the same
instrumented head. In that experiment directory undo only the preceding trial patch
with `git -C experiments apply -R ../scripts/lines.patch`, then apply
`git -C experiments apply ../scripts/early.patch` and run
`scripts/build-lines scripts/early.variants`. Follow the same transfer and measurement
steps with `fifth.plan`, replacing `fourth` with `fifth` in the commands above. Name the
two warm summaries `warm-fifth-raddbg.tsv` and `warm-fifth-sqlite3.tsv`.

The [lookahead comparison](scripts/ahead.patch) starts at the same source as the
alignment experiments, **including** `lines.patch`. Use that tree with `ahead.patch`
applied last and run `scripts/build-lines scripts/ahead.variants`. The [sixth plan](scripts/sixth.plan)
also needs `zid` from the fourth experiment. Use the same sequence and summaries, with
`sixth` in place of `fifth`. For each of these comparisons, `probe-bin` is based on
`44984253b` and `head-probe` on `7c257cc58`.

## Cold compiles

Run from the buster checkout with the pinned Clang on PATH and `W` naming the absolute
work directory. The harness is built from the base. The source of `wf_bench` and its
build inputs is unchanged by the patch. Set a new directory name per comparison.

```sh
export BUSTER_HOST_ARCH=znver5 BUSTER_SWEEP_BASE="$base"
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
mkdir -p build
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
for driver in cc opt; do
    out="$W/sweep$driver"
    export BUSTER_SWEEP_DRIVER="buster-$driver"
    build/wf_bench --sweep build "$out" "$W/wavefront-inputs" "$head"
    cat "$out/revisions"
    build/wf_bench --sweep --clocks send "$out" "$owner-$driver" "$title" "$link"
done
```

The Cloud transport forwards the harness's `tailscale ssh david@benchpress` call to
OpenSSH over the workspace's Tailscale connection. The harness uploads and verifies the
archive itself. Run `build/wf_bench --sweep report "$out"` for each directory. Exit 3
means incomplete. Only report decides the gate. Preserve the manifest, revisions, raw
receipts and samples, report, placement output and the clock rows filtered with
`awk -F '\t' '$1=="sweep-clock-v1" && NF==8' "$out/results/run.log"`. Other log lines can
identify unrelated sessions and are omitted.

Read the linked driver's addresses and the writer code locally, without running a benchmark.
Both sweeps use the filename `buster-cc`, including for the optimizing driver.

```sh
cd "$W"
scripts/shape >shape.tsv
clang -O2 -Ibase/src scripts/walls.c -o scripts/walls -lm
mkdir -p code
for driver in cc opt; do
    scripts/walls "sweep$driver" "sweep$driver/results" >"sweep$driver/walls.tsv"
    for sym in wf_emit_relas wf_fold_local_text_relocs; do
        objdump -d -Mintel --no-show-raw-insn --disassemble="$sym" "sweep$driver/head/p0/buster-cc" |
            sed 's/[[:blank:]]*$//' >"code/$driver-$sym.txt"
    done
done
```

[walls.c](scripts/walls.c) uses the harness's receipt and ratio reader to check each cell,
then recovers the absolute times and verifies the quotient. It accepts a manifest directory
and a directory containing `raw/`. For a published sweep both arguments are the same directory.
The absolute times are the means of the after-self medians in ns. Spread is a fraction.
