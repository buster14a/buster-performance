# Clock and receipt replay for [buster#6528](https://github.com/buster14a/buster/issues/6528)

## Reproduce the tables without a benchmark host

Use two full Git histories, Linux, Bash, GNU core utilities, Git, tar, xz and Clang. Use a new directory each time. The script does no remote lookup. The Buster history needs the two commits below, both now reachable from [the queue merge](https://github.com/buster14a/buster/commit/cf909682887d535949ffbbbdb3a165c6acef3acd). The performance history needs the pinned archive commits and [three later runs](archive/after-sources.tsv). Restore those three runs separately to check the [follow-up](FOLLOWUP.md). Only the first 6,120 s of the live trace enter the throughput estimate.

```sh
cd docs/measurements/benchpress-clocks-6528-2026-12-27
bash analysis/reproduce.sh /path/to/buster /path/to/buster-performance /tmp/clocks-work
SANITIZE=1 bash analysis/reproduce.sh /path/to/buster /path/to/buster-performance /tmp/clocks-san
```

[The script](analysis/reproduce.sh) exports `src/buster` from both commits, compiles the real bench reader twice and compares the printed table, status and accepted-cell index byte for byte. It checks the fixtures, archive, control clocks and live roll-up against the committed results. Sanitizer mode adds ASan and UBSan to the offline programs. It disables leak reporting for the one-shot tools. The standalone sanitizer gate check in [checks](checks/gates.txt) used leak detection.

* Base [4f3f37c27](https://github.com/buster14a/buster/commit/4f3f37c276507f7566ebd900566d800da129f75e) includes [#6512](https://github.com/buster14a/buster/pull/6512) and [#6515](https://github.com/buster14a/buster/pull/6515). The later merge was at 2026-12-26 17:25:13 UTC.
* [9abcd404c](https://github.com/buster14a/buster/commit/9abcd404c16b635becf2bee9d4152e303abc7bf5) adds optional clocks to [the sweep tool](https://github.com/buster14a/buster/blob/9abcd404c16b635becf2bee9d4152e303abc7bf5/src/buster/tools/dev/bench_sweep.c) in the post-Mod-2 layout. It leaves the host, production samples, reader and gate unchanged.
* The usual return values are 0 within limit, 1 over and 3 incomplete. A missing input, a parser error, a changed verdict or a table mismatch stops the reproduction. No partial data counts as a pass. Raw samples are keyed to the exact manifest. A `source.tsv` names a public commit and directory with identical receipts. Other numeric receipts have a per-file SHA-256 list. The script retrieves large files from their [archived commits](ARCHIVED.tsv), checking the Git blob before unpacking them.

## Which clocks can answer which question?

All live durations use one boot of the Ryzen 7 9700X on Benchpress, Linux 6.18.50-2-lts. Times in controller rows are `CLOCK_MONOTONIC_RAW` nanoseconds. In the live tables they are seconds relative to tick 8112994894719865, approximately 2026-12-27 16:50:13.880 UTC. The observed half-open interval ends at [this many seconds](live/seconds). UTC only joins external records. Never difference wall times across machines.

| Clock | What it measures | Where to check |
| --- | --- | --- |
| `admit` | Existing per-driver, per-size admission, once per controller attempt | Controller `runs.tsv`, or rounded `admit` in the old log |
| `request` to `entry` | Whole call up to inner startup, including contention, launching the wrapper and settling | Controller `turns.tsv` |
| Blocked to granted | Kernel FLOCK transitions bracketed by snapshots | [Requests](live/requests.tsv), [joined holds](live/holds.tsv) |
| `set` to `clear` | Observed occupancy from the wrapper's owner-file writes | [Service](live/service.tsv) |
| First settle open to final close of the invocation | Settling, including sync | `settle_s` is a subset of occupancy |
| `entry` to end of `held` | Inner verification, whole cells and sample reading / bookkeeping | [Accounts](live/accounts.tsv) |
| End of `held` to `return` | Printing the batch, command exit and wrapper return | [Controls](controls/cal.tsv) |
| `pause` to `resume` | Sleep after a successful or failed call | Controller `turns.tsv` |

For each controlled turn subtract the bracketed wait from `return − request − held`, reversing endpoints. This gives a range for all wrapper time, including settling. The remaining controller time is total minus admission, calls and pauses. The submitter clock starts in the on-host controller before preparation. Upload and local build time are outside it.

For other sweeps, `owner_s − inner_s` estimates only the portion of the wrapper inside the observed owner interval. The old inner clock rounds to 0.01 s, so allow up to 5 ms rounding per hold in addition to event delivery lag. Only unique matches of a complete hold's ordered cells count here. The other sweeps have no equivalent request and return clocks. No duration uses a message about another holder.

### Passive observation

[observe.c](analysis/observe.c) recorded a slow stream (`trace`) with kernel snapshots and a separate fast inotify stream (`edges`) without kernel reads. These processes never opened a lock for acquisition, read owner text, queried command lines or changed a hook. The observer checked file size on owner close, watched the settle script and CI marker events, and matched FLOCK inodes by the filesystem device reported by `findmnt -no MAJ:MIN -T` (0:39). On this Btrfs mount, `stat`'s subvolume device does not identify the lock in `/proc/locks`.

A snapshot brackets the complete file read, including scheduling delay. Changes trigger resampling. A periodic sample runs about every 2 s. The recorder keeps both sides of each change and occasional unchanged snapshots. The order of waiters can change. Identify a lock actor by a local serial assigned to the kernel PID, never by position in line. Only a recognized sweep directory suffix is retained from the controller or waiter's working directory. Listing the owner's file, reading a log, seeing `flock -n` fail or seeing a wrapper begin would not establish a grant.

On a handoff, several waiters can briefly vanish together as the kernel wakes them. At +693.326 s a [second reader](analysis/continuity.diff) started (`extra`), bridging the same PID across absences under one second. Use the second stream for new requests when available and the original for earlier ones. [kernel.c](analysis/kernel.c) requires positive owner/holder overlap, takes the greatest overlap and checks for reuse. A matching lock open near the initial transition checks continuity. An orphan is excluded even if a later grant can be seen. Count duplicate rows once. Two same-time owner writes can both look like a set by read time. Coalesce them, looking for the clear in the other streams. Keep unmatched or irregular observations separate.

The settled interval includes the adjacent script and interpreter opens. Ignore a later open more than 50 ms after close. One such pair near +4241 s was our checksum of the script. `ci.pid` marks runner ownership, and `ci-waiting` covers the hook's waiting-file lifetime. [hooks.c](analysis/hooks.c) keeps the one-second polling loop and settling outside true waiting. It links a public nightly job only on unique interval containment with allowance for timestamp resolution. [jobs.sh](analysis/jobs.sh) refreshes the optional dispatch metadata. Neither a job conclusion nor a hook alone proves qualification or a landed change.

[activity.c](analysis/activity.c) also watched receipt events from about +2252 s. Match by manifest, event kind and a unique time within 250 ms. Both witnesses stamp receipt notifications on delivery. Use the earlier of the two, keep both in [events.tsv](live/events.tsv), and report their maximum separation. A slow kernel read can deliver a final rename after the next job starts. The independent watcher resolved that at +3452.302 s. For the first 18 linker renames only, [file mtime and ctime](live/early-other.tsv) were converted by linear interpolation of adjacent realtime anchors and had to fit one owner interval. These are workload labels only. Partial writes, other programs and jobs with no recognized receipt can remain unclassified.

Collectors ran with `nice -n 19` on CPU 0. They report their own process CPU in ns, excluding any indirect interference. The active experiments took the ordinary shared lock and used CPU 2. Observer sources, [binary hashes](live/binaries.sha256) and [host script hashes](live/host.sha256) are included for audit. From the bench root the collector arguments were `census 79200 0:39`, `census 79200 0:39 edges`, `continuity 78523 0:39` and `activity 76965`, each with a separate bounded timeout. Compile the collectors with GCC, `-std=c17 -O2 -Wall -Wextra -Werror`. Apply the diff to a copy of `observe.c` for `continuity.c`. The duration above is the intersection selected for the primary and edge streams. Later streams provide cross-checks where present.

### Wait arithmetic

* For a continuously identified request, blocking begins between the start of the preceding absent snapshot and the end of the first blocked snapshot. Grant lies between the start of the last blocked snapshot and the end of the first granted snapshot. Where present, observation of the matching owner write can tighten the upper grant time. Never equate that write with grant. A controlled request itself also limits how early blocking could have begun.
* Lower wait is `max(0, last blocked start − first blocked end)`. Upper wait is `latest grant − earliest attempt`. A direct observation has no sampled blocking, so lower is zero and upper still includes the sampling gap. These are interval estimates conditional on identity continuity. A transient disappearance cannot be excluded. Earliest and latest hold lengths use analogous adjacent snapshot endpoints.
* Use nearest ranks on endpoints independently. [waits.tsv](live/waits.tsv) has served and blocked-only cohorts, plus a sensitivity cut starting 30 minutes in. [sensitivity.tsv](live/sensitivity.tsv) lets every missing pair among observed windows range from zero to infinity. The first and last observations can be censored. A request still waiting or lost without an observed owner is shown separately in [requests.tsv](live/requests.tsv). Never add its lower bound as a completed wait. Never add P and X as separate traffic.
* Sum the distinct owner intervals once. [hours.tsv](live/hours.tsv) also shows the union from observed grant to last still-granted snapshot for matched owners. `confirmed_granted_s` is conservative. [exposure.tsv](live/exposure.tsv) instead intersects each known blocked interval with the services it overlaps. These are requester-seconds and may exceed machine time. Settling is already included in the category columns. Differences below a microsecond in roll-ups come from rounding.

| Code | Population |
| --- | --- |
| M | Machine lock |
| A, B | Full and subset C front-end admission |
| C, D | Full and subset optimized admission |
| E | C++ subset admission |
| S | Sweep holds including both controls |
| G, O | Other sweeps and our controls, respectively |
| F, P in rates | Other full sweeps and other non-full sweeps |
| L, T, I, U | Linker, build times, runner hook, other or unknown |
| P, X in streams | Initial and continuity readers |
| * | All machine windows in service tables, all observed sweep manifests in rates |

A negative wait, age or quantile denotes unavailable data. A zero admission from an old log may be rounded. Always check the associated counts. In `accounts.tsv` a zero `inner_s` with a negative residual denotes no matched completed turn.

[Admission intervals](live/admission.tsv) use the primary stream once. For each witnessed portion of a blocked class request, [admission.c](analysis/admission.c) intersects the wait with observed grants of the same class. The next two columns identify how much of that intersection involved one of the two controls or another submission with the exact same ID. The last column independently intersects the witnessed wait with both controls' **machine** occupancy. These columns overlap. Admission can stay occupied while that controller competes for the machine. Losing time in a class queue does not mean the host was idle or a controller was obsolete.

## What counts as evidence?

[ledger.c](analysis/ledger.c) requires a verified terminal set with the last required receipt renamed inside the observation window. It joins each visible cell to its exact name and manifest, rejecting order conflicts, duplicates and unmatched renames for that completion. The first cohort includes carry-in. The stricter cohort requires the observed admission, every required cell, all turns matched and no left censoring. Neither cohort turns a resume, extra controller, partial directory or `finished` line into additional credit. A full single-driver sweep is one item. The comparison does not imply both drivers were required or measured for any one PR.

[rates.tsv](live/rates.tsv) divides counts by the same elapsed host hours, including idle, other jobs and waiting, with separate columns for within-limit and wholly observed counts. The class-busy denominator is diagnostic and sensitive to boundary crossings. `total_turns / with_total_turns` uses whole logs of completed manifests, even when some of those turns predate observation. The strictly within-window ratio avoids that issue. An exit 1 is completed negative evidence and cannot pass. Readiness to merge, PR throughput and nightly credits are different outcomes.

[turns.c](analysis/turns.c) joins a submitter's timestamp only to a matching controller start on the same host and boot. It separates post-marker held time, the remaining portion of an indivisible cell already in flight, and cells started afterwards. The latter is a potential saving for an owner decision. No job is signalled. A changed head, late merge, incomplete result or missing marker is insufficient to identify stale work. With no marker, organic stale seconds are unknown from zero up to the observed unresolved occupancy. The controls' heads and intent were fixed throughout.

## Validating the clocks and the unchanged policy

### Controlled sweeps

The ordinary `wf_bench --sweep build` compared both revisions on the same pinned inputs. The staged Clang was 23.1.4. For each of `buster-cc` and `buster-opt` I selected `sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk`, checked all eight placements and compared the base and head drivers at every pad byte for byte. The measured compilers are identical. These are diagnostic A/A controls. They cannot establish a compiler speedup. Transmission used `--sweep --clocks send` with the normal admission classes, exclusive wrapper, settling and pause defaults. I did not set a trial lock. `--sweep report` read the receipts. No run used an alternate gate.

[The load observations](controls/load.txt) are mid-turn samples for each control, with the CPU number, utilization, elapsed seconds and process name. I did not take paired before/after snapshots at each boundary. An instantaneous sample cannot exclude transient interference. For the isolated loader experiment I captured [before](probe/cost-before.txt) and [after](probe/cost-after.txt).

[calibrate.c](analysis/calibrate.c) checks one unique machine window per controlled turn, receipt order and publication counts, and measures the residual after all first runs, warm-up and samples. A positive `margin_ns` means the next cell still fit at the next cell's start. A negative margin means it failed to fit even immediately after the preceding cell. The final row of each manifest has a zero sentinel. The real budget uses the longest cell in that turn until a same-corpus reference exists, then budgets a full 25 rounds plus two, adjusted for copies. Nothing shortens or splits a retest.

[The synthetic controller](analysis/fixture.c) links the actual controller, holder and readers with a virtual monotonic clock, trial lock and deterministic producer. [fixtures.sh](analysis/fixtures.sh) compares the original, the patched default and the patched clocked path. It checks ordinary logs after removing diagnostic rows, raw hashes, tables, verdicts, a wrong manifest, release on exact equality at 100 s, both oversize flags, the three-failure cutoff, backoff and resume without rewriting valid receipts. [Negative cases](analysis/reject.sh) also exercise cut and mismatched clocks. [The synthetic lock trace](analysis/synthetic.sh) tests CI overlap, delayed receipts, a lost waiter, a pending waiter, duplicate events and insufficient coverage. These are deterministic tests, never hardware timing.

### Historical sample

The archive cohort is a reproducible convenience sample with admission logs at performance commit `ab65c7e64beeed013951f758359be8ddb45eb9e9`. [The source list](archive/sources.tsv) pins the matching raw files including historical commits. I indexed candidate directories with [names.c](analysis/names.c) and searched for the admission message, including logs stored under other names. Three [additional published directories](archive/supplement.tsv) had matching sanitized host logs. This selects the new admission protocol. It does not assert all comparisons built from the same main revision. No old log alone yields a kernel wait or a rate per machine-hour.

For each exact manifest [reader.c](analysis/reader.c) invokes `wfs_print`, enumerates accepted cells with `wfs_ratio` and gets its next-cell estimate from `wfs_budget_ns`. Sample totals must agree with the reader's round mean times count. [pack.c](analysis/pack.c) matches the ordered log, divides a hold's residual timing equally over its cells, and charges mean verification and sample reading per turn. Pack while elapsed plus next estimate is strictly below 100 seconds. Count every differing end index, including when turn count stays the same. In the clocked controls the measured cell durations replace the within-turn estimate. [archive_log.c](analysis/archive_log.c) parses centiseconds and a fixed event vocabulary, discarding any holder descriptions.

### Isolated diagnostic and sensitivity

A cell starts a fresh process. [The corpus loop](https://github.com/buster14a/buster/blob/9abcd404c16b635becf2bee9d4152e303abc7bf5/src/buster/tools/dev/bench_corpora.c#L287-L321) loads the descriptors and checks the named input before timing. This is separate from the once-per-hold manifest check. [check-cost.c](analysis/check-cost.c) ran only the loader and corpus check under the wrapper on CPU 2 using the CC control's input directory, eight fresh pairs per corpus, four AB and four BA. Arm A called the existing digest routine. Arm B used the system libcrypto SHA256 entry point and paid dynamic loading and initialization on each invocation. Both traverse the same descriptors and verify the same input. A mismatch in count, length or any of the 256 bits of **any** digest, including the final manifest text, aborts the pair. Times include observation and the comparison buffers. They exclude the parent fork/wait and subsequent digest comparison.

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror -I"$HEAD/src/buster/tools/dev" \
  -I"$HEAD/src/buster/compiler/opt" analysis/check-cost.c -o check-cost -ldl -lm
```

[The launch script](analysis/cost.sh) records the historical path relative to the task directory. It was invoked once via the usual host wrapper with a 75 s timeout. The off-host replay only reads [the measured pairs](probe/cost.tsv). It never needs the host or invokes the diagnostic. An isolated comparison cannot establish end-to-end speedup, placement neutrality or portability.

Two separate sensitivities use the per-corpus mean of paired differences, including negative pairs.

1. For the archive, subtract the sum of those differences from the turn's non-sample time and distribute what remains equally. Require sufficient residual before subtracting. With exact clocks, require sufficient residual in each cell. Reapply the same budget with the same samples. AB and BA estimates use the respective four pairs per corpus. They measure order sensitivity. There is only one session, so no confidence limits are claimed.
2. [shadow.c](analysis/shadow.c) freezes observed arrivals, release boundaries in cell order, service order and gaps. Shorten only matched holds with enough residual. Advance the next start by the smaller of its original wait and the preceding finish advance. Stop propagation at an unmeasured acquisition. Run once at each endpoint. The identity pass must reconstruct all times. The faster-loader pass is a fixed-order sensitivity. It cannot predict reordering, new arrivals, feedback from launches or changes in packing. It credits no additional completions. Never add requester-seconds to machine seconds or combine the two projections.

Clocks, method, analysis and conclusions were handled by OpenAI gpt-6.3-astra (Persistent), thread `6b313e9b-12cc-83eb-8bd7-df4c9f611068`. The configured DeepSeek `deepseek-v4.1-flash` workers helped with budget fixture inputs (`261227-174053-e368`), the log parser (`261227-174053-f74c`), archive indexing (`261227-174234-cc27`), wrapping local auxiliary readers (`261227-184859-73cf`), formatting the synthetic edge fixture (`261227-190427-8cd5`) and checking an ancillary log format offline (`261227-194152-e7fc`). They had no host timing or policy role. No share URLs are exposed.
