# Testing the schedules on one B2 tree

[Findings](README.md) · [replay of the historical measurements](EVIDENCE.md)

These are **uncompiled research controls** for [`4f3f37c27`](https://github.com/buster14a/buster/commit/4f3f37c276507f7566ebd900566d800da129f75e). The source contexts, hunk lengths, target paths and composition of the released W9 and K5 edits have been checked as text. No results in the tables come from executing this kit. Use a disposable checkout per arm. Leave all production drivers, CI, scheduling between functions and register allocation unchanged.

## Arms

| Name | Source changes | Question |
|---|---|---|
| A | none | What does the actual integrated driver do? |
| A0 | [schedule.patch](kit/schedule.patch) with `BUSTER_B2_SCHEDULE=0` | How much does the experiment framework itself cost? |
| D | same, 1 | Full reverse SIMD passes until no change and no missed late read |
| S | same, 2 | Only rows with observed reads at entry, then affected predecessors and new reads |
| H | same, 3 | One contiguous reverse traversal, then the dirty ranks that could have missed an update |
| W6 | [release W6](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/kit/w6.patch) | Route changes over transparent paths. Is pushing itself sufficient? |
| W8 | [release W8](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/kit/w8.patch) | Add per-retained-row loop filters to W6 |
| W9 | [release W9](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/kit/w9.patch) | Store one summary per loop |
| P | W9 then [compact.patch](kit/compact.patch) | Pack the three frequently used arrays. Preserve aligned summaries and routing |
| U | W9 then [reuse.patch](kit/reuse.patch) | Compute the first transfer vector once per pop. Keep the original padded storage |
| K5 | [release K5](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/kit/k5.patch) | Shorten discovery and renaming without changing move choices |
| WK | W9 and K5 | Check for interaction with the same timing boundary |

D, S and H hold row width, pull direction, masked tail, write activation and operand draining fixed. The same `0xF4` ternary truth table computes `reads | (out & ~writes)`. All three defer to A0 when a phi directly takes a home. D carries a late read in an already passed rank into the next sweep. S loads the initial reads before the first pop. In H, a self-predecessor needs a revisit even though a read in the current block can be used immediately. A lower rank still ahead of the dense cursor needs no queue entry. The existing ≤64-home dispatch is outside this patch.

Compare D/S/H to both A and A0. Compare W6/W8/W9 to A separately. P changes the stride and load/store masks and rounds the end of the three arrays up to a line before the loop summaries. It keeps `ceil(homes/512)` vectors per operation. Inspect generated code for masked stores, dependent reloads, unaligned line splits and a larger hot loop. Do not select P by bytes alone. For U use [the source cost model](LIMITS.md#reuse-one-vector-across-predecessors). Check whether the released W9 code already hoists the loads, then count the extra branches, line footprint and any spills. In particular test a routed self-loop followed by another predecessor and a value above 512.

## Build and identity

Follow [benchpress](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/docs/commands/benchpress.md), [building](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/docs/commands/build.md), [the checker](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/docs/commands/wavefront-optimizer.md) and [timing](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/docs/commands/wavefront-timing.md). Use the project’s pinned Clang 23.1.4 and LLD for this baseline. Every build, test and measurement on the shared 9700X needs its own `exclusive.sh` hold. Follow its owner, title, link, `cores` and hold-duration rules. Keep the executable directory private to the run. Use the runner’s CPU 2 and verify that its SMT sibling is offline. The offline source and checker examples here assume Bash. On the shared machine execute the relevant payload inside a hold.

Set `R` to this record’s absolute directory, `PILOT` to [the release directory](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26), `OUT` to the absolute directory for fresh executables and `ARM` to the arm name. Pin the source before applying a single experiment. In a separate empty scratch directory the following creates a copy without touching an existing checkout.

```sh
set -euo pipefail
base=4f3f37c276507f7566ebd900566d800da129f75e
git -C "$BUSTER" worktree add --detach "$ARM" "$base"
cd "$ARM"
mkdir -p "$OUT"
```

For the W or K patches, update only the path and allow `git apply` to find the original context. Set `edit` to `w6`, `w8`, `w9` or `k5`. Repeat with `k5` after `w9` for WK. Keep the same source baseline for every arm.

```sh
target=src/buster/compiler/opt/b2_soa.c
sed -e '1d' -e "2c--- a/$target" -e "3c+++ b/$target" \
    "$PILOT/kit/$edit.patch" >"$OUT/$ARM-$edit.diff"
git apply --check "$OUT/$ARM-$edit.diff"
git apply "$OUT/$ARM-$edit.diff"
```

For P apply `git apply "$R/kit/compact.patch"` after W9. For U start again with W9 and apply `git apply "$R/kit/reuse.patch"`. For A0/D/S/H apply `git apply "$R/kit/schedule.patch"` to a clean base and set `MODE` to 0/1/2/3 respectively. Unset `MODE` for A, W and K. The checker includes the pinned test unity unit to access both pre-allocation boundaries. Compile it separately from the timed binary.

```sh
BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags >"$OUT/$ARM.flags"
mapfile -d '' -t zen5 <"$OUT/$ARM.flags"
test "${#zen5[@]}" -gt 0
flags=(-std=c17 -O3 "${zen5[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc)
if [[ -n ${MODE:-} ]]; then flags+=("-DBUSTER_B2_SCHEDULE=$MODE"); fi
clang "${flags[@]}" -c src/tests/compiler/opt/b2.c -o "$OUT/$ARM.o"
clang "${flags[@]}" "$R/kit/state.c" -lm -o "$OUT/$ARM-state"
for pad in 0 512 1024; do
    clang -std=c17 -O3 -DWF_PAD_BYTES="$pad" -c src/buster/tools/dev/pad.c -o "$OUT/$ARM-pad-$pad.o"
    clang -fuse-ld=lld -no-pie "$OUT/$ARM-pad-$pad.o" "$OUT/$ARM.o" -lm -o "$OUT/$ARM-$pad"
    nm -S --size-sort "$OUT/$ARM-$pad" >"$OUT/$ARM-$pad.symbols"
    objdump -d -Mintel "$OUT/$ARM-$pad" >"$OUT/$ARM-$pad.s"
    sha256sum "$OUT/$ARM-$pad"
done
git diff --check
```

Regenerate historical dumps with [the pinned B1 setup](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/REPRODUCE.md#stage-checks) and [its IR command](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/kit/b2kit/ir.sh). It expects `W/inputs` and an absolute output directory with `wf_opt_b1_test`. Check against [the release hashes](tables/identity.tsv). Also generate a second set with current B1 using the same pinned corpus inputs. If the IR format or hashes differ, keep a separate experiment ID. Never mix old and new results. Copy each file once per comparison and use the exact same path for both executables.

Run A first in `OUT`, then the contenders. The checked `.live` file contains the instruction mask, write flags, pre-match use counts, ordered XBB numbers and reachable rows. The added `.vm` file contains the order, per-block slices, folded flags, post-match counts, positions of live writes, frame size and the complete 32-byte virtual operations. `--verify` checks the final machine output separately. A difference in the numbering alone is a failure for this experiment. Keep the first mismatch and stop promoting the arm.

```sh
cd "$OUT"
"./$ARM-0" --self-test
"./$ARM-0" --exec
for d in raddbg sqlite3 lvm; do
    "./$ARM-state" "$d.wfir" "$ARM-$d.vm" >"$ARM-$d.live"
    "./$ARM-0" --dump "$d.wfir" --verify --dump-mop "$ARM-$d.mop" --dump-enc "$ARM-$d.enc"
    sha256sum "$d.wfir" "$ARM-$d".{live,vm,mop,enc}
    for ext in live vm mop enc; do
        cmp "A-$d.$ext" "$ARM-$d.$ext"
    done
    "./$ARM-0" --dump "$d.wfir" --faults
done
```

Check each placement against A before collecting counters. Confirm the new tests catch deliberately broken scratch versions. Keep one fixture task for operand hazards and one for loop routing. Do not delegate performance decisions or measurements.

* **K5.** Term reads and snapshots, value reads in the terminator, call after definition versus defining call, simultaneous definition and home read, commutable and forbidden two-address ties, `write_over`, all three source slots, foreign definitions and non-instruction values, mutually dependent writes and shared values. Require the exact remap suffix and cleanup of aliases. The existing write guard and coalescing tests still decide. Do not decrement a foreign use count.
* **W9.** Transparent forks and joins with equal and unequal previous writers, late reads from DCE, self-loops, inner writes and outer live-through homes, forward and unreachable predecessors, entry through two blocks, direct home phi inputs, 64/65 and 512/513 boundaries. Check the original layout against `loops.from`, parent-before-child numbering, every filtered edge’s actual target header, and the zero-loop case. Inject allocation failures before mutation. If the certificate or indexing cannot be proved, retain the original solver for that class.
* **Integration.** Run the current full `wf_gates` including optimizer verification, both supported host implementations, sanitizer and planted-fault checks, the differential tests and the pinned project object comparisons. Compare objects on every corpus, including whole Lua 33. A match on three dumps does not cover the full sweep.

## Count work separately

Use a second source copy. Build only [state.c](kit/state.c) with the counting changes, invoke it once per dump and save stderr. Recheck both binary outputs against the uninstrumented arm. `--verify` can run a function twice for certificate checks. Mixing its stderr into this census would double-count.

* For A0/D/S/H compile with `-DBUSTER_B2_COUNT` as well as the schedule number.
* For W6, W8 and W9 apply [count-w6](kit/count-w6.patch), [count-w8](kit/count-w8.patch) or [count-w9](kit/count-w9.patch) respectively on top of the corresponding release patch.
* For P and U apply [count-compact](kit/count-compact.patch) and [count-reuse](kit/count-reuse.patch) respectively on the completed arm. Compare the PUSH records with W9. Expect identical work counts. Only scratch size may change on P.
* For the original matcher or K5 use [count-base](kit/count-base.patch) on A or [count-k5](kit/count-k5.patch) on K5. The extra argument carries the function ID only in this counting build.

Read these tab-separated records in emission order. Join by corpus and function, and by block for `SCAN`. Any missing eligible function needs an explicit fallback explanation.

| Tag | Fields after tag |
|---|---|
| `PULL` | function, policy, homes, allocated blocks, reachable blocks, phi fallback, outer passes, visits, bitmap pops, successor arcs, writes examined, writes woken, changed rows, temporary arena bytes including alignment |
| `PUSH` | function, homes, allocated blocks, reachable blocks, kept rows, retained-header flag, loops, visits, reachable predecessor arcs, writes examined, writes woken, changed sends, returns to an equal or higher row, empty bitmap words skipped, temporary arena bytes including alignment |
| `SCAN` | function, block, writes, body rows, total rows, discovery rows inspected, remap rows visited, assignments coalesced, moves, terminator conflict |

Report actual row visits alongside queue pops. Count one pull traversal of a successor list per visit before vector-width scaling. Each pull row and arc processes `ceil(homes/512)` vectors. Each push arc computes a transfer on the same number of vectors. Changed sends and changed pull rows have different meanings. Wakes must agree. For Match, compare `inspected + remap` by write count. The counters exclude snapshot handling, moves and scratch setup. Separate logical rows from hardware bytes. Compare transient arena growth with the smaller retained value after the solve.

## 9700X counters

[Pairs driver](kit/pairs.c) runs one kernel, one group, one pad and one four-round block per invocation. Use the same binary as in the placement checks. Check `perf list --details` on the machine first. The raw names below follow the [Zen 5 event tables](https://github.com/torvalds/linux/tree/master/tools/perf/pmu-events/arch/x86/amdzen5). No generic L1I alias.

| Group | User events, with cycles repeated as a drift check |
|---|---|
| `core` | cycles, instructions, branches, branch misses |
| `front` | cycles, I-cache misses `18e/18`, op-cache misses `28f/04` and hits `28f/03` |
| `data` | cycles, demand data fills `43/ff`, L2 data accesses `64/f8` and L2 data misses `64/08` |

Use a fresh comparison directory with the three hashed `.wfir` files and four **regular, separate** copies each of the baseline and candidate per pad. The names `base-0-0` to `base-0-3` and `test-0-0` to `test-0-3` select pad zero. Repeat for 512 and 1024. Use new destinations, verify the checksums and inodes, and do not hard-link. Compile the controller once. The sample below shows a single hold. Set `OWNER` and `TITLE` to the current session’s details and save lock messages as well as stderr.

```sh
export EXCLUSIVE_OWNER="$OWNER" EXCLUSIVE_TITLE="$TITLE"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5620
lock=$HOME/buster-fast-bench/exclusive.sh
"$lock" clang -std=c17 -O3 -Wall -Wextra -Werror "$R/kit/pairs.c" -lm -o pairs
for n in 0 1 2 3; do
    cp --reflink=never "$OUT/A-0" "base-0-$n"
    cp --reflink=never "$OUT/W9-0" "test-0-$n"
done
sha256sum ./*.wfir base-0-* test-0-*
"$lock" taskset -c 2 ./pairs live core 0 0 >live-core-0-0.tsv 2>live-core-0-0.log
```

Run the other block, placements and groups in rotated order, one lock per invocation. For the larger arms keep each hold short, splitting at placements. Require a zero exit and 192 event rows per block, plus a header. Keep the stderr log with every RUN command and its original counts. Confirm the lock wrapper’s messages are separate from the table before reading it. Each event must run for 99.5–100% of enabled time. A different event spelling, duplicate, unavailable count or short run invalidates the block. Resolve event syntax on the host before taking more data.

The controller alternates short and long executions. For each round it rotates four roles through the four slots with every ordered pair of distinct successive roles occurring once per block per corpus. Roles 0 and 2 are the same baseline in different files, roles 1 and 3 the same contender in different files. Block 0 uses files 0 and 1, block 1 uses 2 and 3. Use the paired per-iteration difference of the mean of roles 0 and 2 minus the mean of roles 1 and 3. Also report both absolute within-build differences and each copy pair separately. Preserve negative slopes for small noisy events. Do not silently clamp or pool the cycle readings of different groups.

At each placement report each block, its median gain and the within-build spreads. Compare the observed timing effect to both sets of duplicate runs. Repeat a borderline result with new copies, especially SQLite W9. Print absolute events, per-thousand-IR rates, IPC, op-cache miss fraction and L2 miss fraction. Collect symbol sizes and assembly at the exact pads. Check the mix of masked memory operations, dependent reloads, branch sites and text moved across lines or pages. A change in one event without a corresponding cycle change is a diagnostic.

### Decision sequence

1. Require byte identity and the independent cases first. Use `live` for the solver controls, `match` for K5 and for the interaction, and `all` for the survivors. `all` runs the existing full B2 unchanged after matching. Compare K5 vs A, W9 vs A, WK vs K5 and WK vs W9. Use identical input sets. With costs measured at the same boundary, report `cost(WK) − cost(K5) − cost(W9) + cost(A)`, where positive means less gain than additivity. Do not combine a live-only measurement with a live-plus-match measurement.
2. For this experiment I would require a gain larger than both copy spreads at the important placements, or a new independent confirmation. Flag regressions on small inputs, large, deeply nested functions and SQLite branch misses separately. Test the 48 KiB footprint screen and direct measurements of queue density on held-out functions before committing to a crossover. Avoid function IDs or corpus names in driver dispatch.
3. For each final candidate commit use the repository’s `wf_bench --sweep`, Release flags and placement checks. The command below uses the integrated source as the explicit base. Repeat against current main if it has moved before landing. Use the same corpus hashes and placement substitutions on both sides. Retain the manifest and all receipts.

```sh
export BUSTER_SWEEP_DRIVER=buster-opt
export BUSTER_SWEEP_BASE=4f3f37c276507f7566ebd900566d800da129f75e
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
build/wf_bench --sweep build "$SWEEP" "$INPUTS" "$REV"
build/wf_bench --sweep send "$SWEEP" "$OWNER" "$TITLE" "$EXCLUSIVE_LINK"
build/wf_bench --sweep report "$SWEEP"
```

Use the usual `buster-cc` control on SQLite and shell. Follow the [standard completion and retest rules](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/docs/commands/wavefront-timing.md) including the 1.01 worst-cell gate. For a speed claim also require an effect beyond copy and placement variability. Report the mean of the 64 unrounded optimizing ratios, per-project means, worst pad, work census and separate user and kernel events. Keep object emission and normal cold costs in the measurement. If the combined change does not beat the simpler winning arm, keep the simpler arm.

## Provenance

The one-off C tools and patches derive from the [pinned Buster source](https://github.com/buster14a/buster/commit/4f3f37c276507f7566ebd900566d800da129f75e) and the [released B2 kit](https://github.com/buster14a/buster-performance/tree/645bc9de619d04e06a13c9684cd747c4760b471a/docs/measurements/wavefront-opt-5520-handoff-2026-12-26/kit/b2kit), including its `livecheck.c` and high/low repetition method. The schedule, compact-row and reuse patches are new experimental modifications. The count patches add instrumentation exclusively to research builds. Retain [Buster’s license](https://github.com/buster14a/buster/blob/4f3f37c276507f7566ebd900566d800da129f75e/LICENSE) and notices with the source. Store new performance receipts in this repository within the size limits. Keep dumps, binaries and full profiles out of Git.
