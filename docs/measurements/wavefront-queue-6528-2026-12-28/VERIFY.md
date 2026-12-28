# Reproduce the offline record

[Findings](README.md) · [Methods](METHODS.md) · [Checks](results/tests.txt)

The [initial plan](https://github.com/buster14a/buster-performance/commit/54c1c19f0a)
and [holdout selection](https://github.com/buster14a/buster-performance/commit/d34cec9db6)
were checkpointed before their respective comparisons. The
[early-release test](https://github.com/buster14a/buster-performance/commit/906d58e53a),
[outside priority change](https://github.com/buster14a/buster-performance/commit/f005861a8e)
and [confirmation](https://github.com/buster14a/buster-performance/commit/243c9c58b8)
each have a separate seed range. The final tables include the corrections below.

Use a Linux checkout and a writable scratch directory outside both trees.
The examples start in this directory. Set `BUSTER` and `PERFORMANCE` to the
absolute roots of the two repositories and `SCRATCH` to an existing scratch
directory. Each invocation creates a new child and refuses reuse.

## Replay the tables

Only this directory and the sibling
[December 27 live tables](../benchpress-clocks-6528-2026-12-27/live)
are required. The name `live` identifies archived data. The command reads
local files, checks [input hashes](inputs.sha256), builds C17 executables,
runs the positive and negative fixtures and byte-compares every generated
table and test summary with [results](results). The
[replay log](checks/replay.txt) shows the expected successful checks.

```sh
bash analysis/replay.sh "$SCRATCH/clang"
CC=gcc bash analysis/replay.sh "$SCRATCH/gcc"
SANITIZE=1 bash analysis/replay.sh "$SCRATCH/asan"
SANITIZE=memory bash analysis/replay.sh "$SCRATCH/msan"
```

Use Clang by default. The script records all compiler switches, including
the warning and sanitizer flags. The sanitizer runs require the corresponding
Clang runtimes. The offline replays ran on a Cloud guest reporting AMD EPYC
9V74, Linux 6.18.64 x86-64, Clang 22.1.8, GCC 14.2.0, Git 2.52.0 and
Bash 5.2.37. No request was sent to the timing host. Wall times in the
results come from pinned evidence and synthetic event clocks.

The [build identities](checks/builds.tsv) give SHA-256 for both compiler
executables, the replay tools, the dispatch check and the raw rebuilds.
The keys `raw-ordinary` and `raw-san` identify the plain and sanitized
profile rebuilds. Paths are relative to each command's output directory.
Use `sha256sum` there to identify an executable. Build paths and debug
symbols can change binary bytes across checkouts. Compare the tables,
reports and checks for exact reproducibility.

## Check what dispatch can see

The [dispatch check](analysis/dispatch.c) uses the 25% spare-time
experiment, seeds 3,201–4,224. Run it from this directory after checking
the inputs. This is a separate check on the frozen policy.

```sh
mkdir "$SCRATCH/dispatch"
clang -std=c17 -O2 -Wall -Wextra -Werror analysis/dispatch.c -lm -o "$SCRATCH/dispatch/dispatch"
"$SCRATCH/dispatch/dispatch" ../benchpress-clocks-6528-2026-12-27/live/holds.tsv >"$SCRATCH/dispatch/dispatch.txt"
cmp "$SCRATCH/dispatch/dispatch.txt" checks/dispatch.txt
```

The GCC, ASan + UBSan and MSan versions used the corresponding compiler
and flags from [replay.sh](analysis/replay.sh), with the same output.

Changing the synthetic outcome labels while retaining the entire cost
profile left [all 1,355,486 grants](checks/dispatch.txt) identical through
drain. No sample or archived report was changed. At each distinct owner
decision time, drop that decision and every later one. Compare all earlier
grants, including job, turn, request, start and elapsed service through the
tick before that decision. The 29,898 cuts matched, with 2,143,476 grant
comparisons including repeated prefixes. Both checks retain the continuing
timetable. The timetable itself can reveal information about future service.

## Rebuild the profiles and audit the gate

The longer check also needs Bash, Git, GNU core utilities, awk, tar and
the local historical objects for the
[earlier replay](../benchpress-clocks-6528-2026-12-27/METHODS.md).
Use complete histories with the commits named by the source tables and
`ARCHIVED.tsv` present. A shallow or filtered checkout with missing objects
cannot perform this step. [rebuild.sh](analysis/rebuild.sh) disables lazy
fetches and Git transports. It extracts pinned sources and data into a new
directory. It never uses the remote `report` subcommand.

```sh
bash analysis/rebuild.sh "$BUSTER" "$PERFORMANCE" "$SCRATCH/raw"
SANITIZE=1 bash analysis/rebuild.sh "$BUSTER" "$PERFORMANCE" "$SCRATCH/raw-san"
```

| Pin | Purpose |
| --- | --- |
| Buster `4f3f37c276507f7566ebd900566d800da129f75e` | Reader before clocks |
| Buster `9abcd404c16b635becf2bee9d4152e303abc7bf5` | Clock instrumentation reader |
| Buster `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` | Reader at study start |
| Performance `41acd1e6701336642fb6cdc014b2a648ed1e2474` | Earlier record and six additional controller records |

The ordinary and ASan + UBSan profile rebuilds produced the same
[check log](checks/rebuild.txt). The one-shot production
CLI retains allocations until exit, so these two-sanitizer reader runs turn
off leak detection. The independent queue checks do not require that exception.
The original study's virtual-clock and corruption suites also run. Its
[reader wrapper](../benchpress-clocks-6528-2026-12-27/analysis/reader.c)
calls the pinned production `wfs_print` and indexes cells accepted by
`wfs_read`. The wrapper receives a local directory with the original
manifest. It cannot certify hardware provenance or authenticate a marker.
For archives lacking the machine file, the earlier reproducer supplies
the recorded processor label to that reader. This is a local metadata
fixture. It neither contacts the original machine nor times a new build.

* All three readers agreed byte-for-byte on the printed output and accepted
  index for each of 34 sets. Exit statuses agreed on 27 within, four over and
  three incomplete. An operational failure with no terminal index does not
  count as over. [reports.tsv](inputs/reports.tsv) records hashes.
* [extract.c](analysis/extract.c) found 1,880 accepted cells including
  partial sets. The 31 complete templates supply 1,800 cells, 1,708 shortened
  first passes and 24 full retests. All 204 turn boundaries agreed with
  the production budget audit. The script also verifies the base, head,
  driver and full corpus count for each of the three paired templates.
* [receipts.sh](analysis/receipts.sh) changes disposable copies only. Tested
  exact ratios of 1.010000 and 1.010001 on the first pass and on the repeat.
  The latter first pass needs a repeat and the latter repeat fails the gate.
  Tested all six legal short prefixes, 12/14/24 invalid prefixes, a short
  prefix failing recomputation, missing cells, a 23-round repeat, wrong
  identity, placement, slot, state, copy or count, zero times, duplicated
  rows, truncation and restoration. A restored set must reproduce the
  original printed output and index.
* [test.c](analysis/test.c) exercises 21 hand-worked boundaries and
  5,400 start/interior/end marks across all archived cells. For each of
  the 31 profiles a mark inside or exactly at the end of the last cell
  leaves the final publication visible but ineligible, 62 cases. It covers
  admission and machine cutoffs, a simultaneous nightly job, verification,
  settlement, interrupted work, successful reset, three failures, the
  30 s backoff, explicit resume under a different run, 121 and 122 s
  indivisible cells and the exact 120 s boundary. An appointment with one
  nanosecond less than 120 s of slack cannot be used to advance a turn.
  A waiting ordinary job can yield to a sweep with exactly 120 s spare.
  An extra reserve or a nightly job waiting behind it blocks that exception.
  [reject.sh](analysis/reject.sh) rejects 13 malformed input sets separately
  from the hash check.
* [small.h](analysis/small.h) independently enumerates the interleavings
  of four one-turn jobs in three classes and a 17 s outsider over two cutoffs
  per arrival pattern and eight possible marker settings per job. It uses direct event arithmetic
  for each selected order. No voluntary delay beyond the chosen job's
  readiness is allowed. Each pattern had 8,192 queues and 76,320 legal orders.
  The price bound covered all optima. These finite checks give no general
  optimality guarantee.

| Outside request | Cutoffs, s | Aged at best count | Release at best count | Slack at best count | Tight bounds |
| --- | --- | ---: | ---: | ---: | ---: |
| Nightly at 10 s | 145, 205 | 7,693 | 7,693 | 7,693 | 7,543 |
| Ordinary at 3 s | 75, 145 | 7,702 | 7,702 | 7,967 | 7,404 |

## Review and disposition

The [earlier clocks review](https://github.com/buster14a/buster/pull/6561)
raised identity scope, missing joins and wrapper accounting. The rebuild
runs the original duplicate, cut-stream and mismatched-key rejections,
parses each later stream separately and binds its indices to the manifest.
The observed analysis retains wrapper time. No unpaired kernel observation
is silently assigned a wait, and an entry clock is never relabeled a grant.

Clang and GCC static analysis of `extract.c` questioned whether the file
pointer survived a read into another field of the same struct. Tracing
`openat` and `close` across the 34 sets found all 66 table opens matched
by successful closes, including eight clock files. The loader now passes
the file separately from the row buffer, reports a failed open directly
and closes even an empty file before rejecting it. Both analyzers cleared
the extractor. Missing and empty index tests both exit 2. Both scripts
rejected an existing output directory without overwriting its contents.
A changed report index failed the hash check before compilation.

The owner of this study designed and evaluated the policies. DeepSeek
`deepseek-v4.1-flash` supplied bounded, read-only feedback and fixtures.

| Worker | What was checked |
| --- | --- |
| `261228-131945-4acb` | Receipt constraints, status ambiguity and marker scope. Verified the production count directly. Two runs × four arms × copies gives 16 samples per first-pass round or 32 on a repeat. Require a matching terminal index. A formatted observation cannot authorize cancellation. |
| `261228-131946-2a2f` | Supplied [21 hand-calculated cases](inputs/retirement.tsv). Independently checked the 10 s nightly block, 7.7 and 5.7 s turns, 1 s pause, 13.4 s total occupancy and 24.4 s final publication. |
| `261228-133600-1222` | The broader chronology check hit its time limit without a report. A smaller request followed. |
| `261228-135915-50c4` | Found omitted cleanup after a marker inside the final cell and a hidden third failure. The model now charges release tails on early exits, retains the final failure and gives a terminal third failure precedence. Added a 20 ms publication, 25 ms cutoff and 30 ms close, plus mid-cell, partial and failure cases. |

The cleanup correction changed occupancy and drain arithmetic. Counts of
qualified and completed results in the policy comparisons stayed the same.
A separate audit found that a marker during the last cell had retained the
cell count while omitting its final timestamp. The replay now always records
that successful publication as obsolete when the marker wins. Qualification
is a separate test. The [selection rules](FOLLOWUP.md) remained fixed
for their respective checks on new seeds.
