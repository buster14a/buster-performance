# Where Benchpress time goes after #6512 and #6515

**Keep the lock and sweep rules as they are. Trial faster per-cell input verification separately.** The active queue dominated submitters' latency. The machine was doing work during those waits. Repeated input hashing is a smaller, measured opportunity that leaves the number of checks intact. The estimate is 4.55 s per full 64-cell pass. There is no demonstrated gain in completions.

The [clocks-only study](https://github.com/buster14a/buster/issues/6528) uses a fixed **102-minute window** ending on Dec 27 at about 18:32:14 UTC. [The opt-in clocks](https://github.com/buster14a/buster/pull/6561) merged through the [normal queue](https://github.com/buster14a/buster/actions/runs/52164556573). The window was busy and includes two deliberately submitted controls. Neither a typical day nor the overnight workload is represented. No CI hook ran in this window. [Methods and reproduction](METHODS.md) describe the uncertainty.

Two other sweeps finished in 1.7 machine-hours, **1.18/h excluding controls**. Both had arrived before observation began. The observed median machine wait was **203.91–204.56 s** on 24 usable sweep calls. Across the 13 controlled calls, the wrapper took **7.59–16.63 s** including 7.52 s of settling. No owner-confirmed stale seconds were observed. Actual stale work remains unknown.

The [revision-change analysis](FOLLOWUP.md) separates 421.94 s after a base change from a second case where a head change would have mislabeled 725.63 s of wanted work. [Three later published results](FOLLOWUP.md#later-receipt-replay) add 195 cells and 21 logged turns to the replay checks only. The live denominator and numerator are unchanged.

## Measured on Benchpress

This cut covers **6,120 seconds** from 2026-12-27 16:50:13.88 UTC. Each row describes a different view of the same host. Sweep rows overlap. The [hourly accounting](live/hours.tsv) attributes 6119.70 s to owner intervals. The conservative union of observed grant intervals is 5996.75 s. The passive listeners used a combined 0.434 process CPU seconds to their last recorded [heartbeats](live/health.tsv). Their indirect impact is unknown.

| Work | Usable waits / windows | Seen blocked | p50 wait s | p95 wait s | Oldest served s | >120 s / whole | Occupied s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| All | 117/133 | 117 | 213.90–215.61 | 357.26–359.54 | 403.86–406.08 | 1/131 | 6119.70 |
| Sweeps | 24/26 | 24 | 203.91–204.56 | 287.84–289.56 | 380.83–382.43 | 0/26 | 2060.84 |
| Sweeps excluding controls | 11/13 | 11 | 177.86–178.80 | 380.83–382.43 | 380.83–382.43 | 0/13 | 994.04 |
| Two controls | 13/13 | 13 | 210.45–211.62 | 287.84–289.56 | 287.84–289.56 | 0/13 | 1066.80 |
| Linker | 19/22 | 19 | 184.37–186.84 | 357.43–359.73 | 357.43–359.73 | 0/21 | 1642.01 |
| Other / unknown | 74/85 | 74 | 230.23–231.83 | 357.26–359.54 | 403.86–406.08 | 1/84 | 2416.86 |

[Machine waits](live/waits.tsv) are kernel-observation intervals. The endpoints include snapshot timing uncertainty. A directly observed grant with no blocked snapshot can still hide a short wait. The [sensitivity table](live/sensitivity.tsv) lets every missing pair among observed windows take any value. Only whole owner windows enter the long-hold column. [Service](live/service.tsv) gives separate kernel bounds. [Requests](live/requests.tsv) retains censored arrivals.

The measured lower endpoint for sweep blocking totals 4834.68 requester-seconds. [Overlap](live/exposure.tsv) assigns 554.49 to other sweep service, 1776.81 to linker work, 0.00 to build times, 0.00 to the CI hook and 2503.18 to other or unidentified work. The remaining 0.20 s fall between windows. Settling accounts for 64.33 s **within** those categories. Waiters overlap each other. Saving all their time is not a machine-capacity estimate.

## What finished

| Sweep population | IDs | Complete | Within 1% | Over | Complete / host h | Wholly observed | Wholly observed / host h | Logged turns / completion |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| All | 6 | 4 | 4 | 0 | 2.353 | 2 | 1.176 | 7.50 |
| Excluding controls | 4 | 2 | 2 | 0 | 1.176 | 0 | 0.000 | 8.50 |
| Of those, full | 4 | 2 | 2 | 0 | 1.176 | 0 | 0.000 | 8.50 |
| Controls alone | 2 | 2 | 2 | 0 | 1.176 | 2 | 1.176 | 6.50 |
| All full cc | 2 | 1 | 1 | 0 | 0.588 | 1 | 0.588 | 3.00 |
| All full opt | 4 | 3 | 3 | 0 | 1.765 | 1 | 0.588 | 9.00 |

A completion requires an in-window final receipt and a complete set accepted by both production readers for the exact manifest. An over-limit result is useful negative evidence. The denominator is elapsed machine time including idle, waits and unrelated work. It stays fixed even for the rows excluding controls. These are counts of **single-driver manifests**. No credit for a PR, a new head, a second controller or a nightly job follows from these counts. Check the [per-manifest join](live/evidence.tsv) and [rates](live/rates.tsv) for carry-in, missing receipts and log coverage.

Both other completions were already in flight at the start. One had 21 of its 64 cells left to publish. The other had all 64 left. I verified their exact numeric receipts against the [first](observed/6837f162ad4560a9/source.tsv) and [second](observed/49de802e9c4b0725/source.tsv) published sets. These controllers reported 1,149.33 and 1,722.71 s in admission, some of it before observation. Both controls started and finished in the window. All 214 observed renames matched accepted cells.

## Missing waits, duplicate submissions and stale work

* One sweep waiter was already present at the start. Another lacked an uninterrupted identity through handoff. Counting the two missing waits as anywhere from zero to unbounded widens the median to 192.69–208.29 s and leaves the upper p95 unbounded. Starting 30 minutes in gives 17 usable waits out of 17 served, median 207.97–209.46 s and p95 380.83–382.43 s. Seven machine waiters were still visible at the cut. The oldest had already waited at least 163.43 s.
* No sweep held the machine over 120 s. The maximum owner interval was 98.61 s. The [one longer interval](live/holds.tsv) was turn 61, **189.88 s** (kernel bracket 187.96–189.90), without a recognized workload. Its cause is unknown. A separate 8.45 s measurement in turn 62 was the loader probe for this study.
* [Admission](live/admission.tsv) and machine occupancy overlap. Optimized manifest `f56e4ac69a7a540e` waited 3,829.89–3,832.78 s in its class ([logged 3,831.08](live/admission-notes.tsv)). The opt control held that class for at least 2,901.63 s of the witnessed wait. Both controls together occupied the machine for 808.87 s within the same witnessed wait. Do not count the entire admission delay as an opportunity to free machine time.
* Two admissions for `356cd801ce866beb` shared the same identity. The first machine call waited 287.62–288.55 s and occupied 0.793 s including 0.788 s of settling. It published no cell. The next admission had been blocked behind that same ID for at least 415.74 s. No cancellation reason can be inferred.
* **Zero confirmed post-supersession seconds.** The actual organic cost remains unknown. With no owner marker, even a conservative exposure interval of 0–994.04 occupied seconds cannot identify a saving. Among matched inner clocks the corresponding ceiling is 986.27 s. [Three later-replaced heads](earlier/README.md) had cost 2,450.62 s before this window, all before the recorded replacements. [PR #6559](https://github.com/buster14a/buster/pull/6559#issuecomment-8126719394) shows why a new public head cannot stand in for the submitter. The fixtures positively detect 498.6544 s following a change while waiting, and separate a 119 s indivisible remainder from 377.6544 s of later cells when a change comes mid-cell. None of the synthetic seconds enter the live totals.

## What the two controllers measured

[CC](controls/64037b9b36656297/report.md) and [opt](controls/8d50b450355d9906/report.md) compared 4f3f37c27 with 9abcd404c on the 9700X. The measured compiler bytes were identical across arms at each of the eight pads. Each driver ran all eight corpora. The slowest controlling ratios were **1.0067** and **1.0031** respectively. The gate remains 1.01 per controlling placement. These A/A controls serve to check the clocks.

| Driver | Turns | Total s | Admission s | Machine wait s | Wrapper s | Of which settling s | Inner s | Pauses s | Other s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| cc | 3 | 844.53 | <0.001 | 584.97–585.70 | 1.71–2.43 | 1.69 | 255.09 | 2.00 | 0.033 |
| opt | 10 | 4410.19 | 1507.39 | 2075.40–2083.71 | 5.88–14.20 | 5.83 | 804.12 | 9.00 | 0.076 |

The wrapper includes startup, settling, return and clock printing. Pair a **lower wait with the upper wrapper** to reconcile each total. The complete [join](controls/cal.tsv) tightens the kernel intervals with each controller's request time. The wait table above uses kernel edges for all requests so its control ranges can be wider. The [clocked replay](controls/control-model.tsv) matches every logged boundary. [Cell margins](controls/costs.tsv) check both continued and released turns.

For the other sweeps, 12 whole turns join to logged inner intervals of 986.27 s. The owner window outside those inner clocks totals about 6.97 s, including 6.94 s settling. Their logs omit the rest of the call. Rounding alone allows ±0.060 s on this difference. See [the accounts](live/accounts.tsv) for unmapped time.

There was one deciding retest. Opt at p3696 on musl1336 first read 1.0154 in 25 rounds. With only 64 receipts both readers returned 3. The full 25-round, eight-copy retest took 58.76 inner seconds, read 1.0010 and left the first 64 files byte-identical. Both readers then returned 0. No result or slower first pass was dropped. CC needed no retest. All 129 measured cells matched to the published receipts.

## Which intervention is worth a trial?

**First test faster SHA-256 for the repeated per-cell input check.** Keep every byte, digest, manifest comparison, cold start and publication requirement. This is the largest directly measured, potentially removable sweep cost I could isolate without changing qualification or scheduling. The experiment ran separately. No production hash path or dependency changed.

* Loading and checking the descriptors for one full pass took **6.042 s vs 1.495 s** in [64 fresh pairs](probe/cost.tsv). All 41,416 digests and lengths agreed. The alternative was faster in 63 pairs. Three RAD corpora account for 3.53 of the 4.55 s difference. The per-turn manifest check is separate.
* [Replaying 18 complete archival comparisons](archive/README.md) with full receipts reproduces all 99 turns, no holds over 120 s and no change of verdict. With the isolated cost difference, the central estimate is **63.70 s of 7,763.23 s** (0.82%), still 99 turns and 20 changed boundaries. This is less than one percentage point of the archived inner time. A large queue does not mean all of it is recoverable.
* [Fixed-order shadow](live/shadow.tsv) applies the measured difference to paired turns only. It saves an estimated 15.25 s of service in this trace. Predicted sweep p50 becomes 194.40–195.04 s, p95 286.48–287.41 s and oldest served wait 372.19–373.79 s. This replay holds arrivals, turn count, cells per turn, over-limit results and completions fixed. It assumes no stale work is removed. No additional completions are claimed.

A follow-up should compare fresh complete arms under the existing wrapper on matched inputs, including full cc and opt, subsets, all placements, repeats and untouched pauses. Verify any faster path against the portable implementation on valid and corrupted inputs. Require identical receipts and verdicts on identical samples, a usable portable fallback and a measurable reduction in whole-run cost. Reject a mismatch, starvation, a fall in completions, a worse tail or additional long holds. Recheck compiler placement and the 1% gate. Leave admission, packing, lock ownership, settling, retirement and qualification alone.

## Reproduce and inspect

The [method and commands](METHODS.md) cover the receipt checks, two independent clock streams, uncertainty, sample selection and shadow assumptions. The fixtures include a simultaneous nightly contender, a cold 121 s first cell, a 122 s final retest, exact release margin, supersession, damaged verification, interruption and restart. Oversize cells remain indivisible and explicitly visible. The same samples give identical ordinary output, receipts and verdicts with clocks off and on, including over and incomplete results.

The [bench self-tests](checks/bench.txt) passed directly, with ASan + UBSan, with MSan and with TSan. The local [gate log](checks/gates.txt) retains the Cloud sanitizer watchdog failure. The B2 executor took 161.1 s standalone on the same invocation, over its 120 s budget. It matched all 27,572 functions on 666,851 inputs. The remaining sanitizer steps and other groups passed separately. The watchdog and tests were unchanged.
