# Which superseded work can the queue recover?

[Wavefront #6528](https://github.com/buster14a/buster/issues/6528) · Offline study · 28 December 2026

**Keep the live scheduler and packing as they are.** No owner confirmed
a withdrawal during the observed window, so there is no measured saving.
Simple retirement in arrival order lost results in individual simulations.

The [highest-yielding offline rule](#more-passes-when-ordinary-outside-jobs-can-wait-for-their-own-slots)
retired only explicitly marked work and reserved the original start time of
every remaining turn. It used spare time for ready sweeps, even ahead of
ordinary outside requests, whenever an entire 120 s fit. With an assumed
25% probability of a mark it delivered **3.777 vs 3.338 qualified results
per elapsed machine-hour (+13.1%)**. A separate set of queues gave 3.783
vs 3.348/h. It needs the future timetable and it increased the longest
served wait from 963 to 1,411 s in the first of those two comparisons.

The first useful signal for an owner is an explicit decision about one exact
generation. A changed head or base is insufficient. The existing
[review-first rule](https://github.com/buster14a/buster/pull/6666) can prevent
a discarded submission at source. Its 27 submissions for 13 issues and
37-minute median among 17 admitted controllers do not identify which runs were
unwanted. This study makes no estimate of savings from that rule.

## What was observed

The [December 27 clock record](../benchpress-clocks-6528-2026-12-27/README.md)
covers a fixed **6,120 s**. I reproduced 133 owner intervals, 26 sweep calls
and 214 accepted cell publications. Two non-control manifests finished inside 1%,
**1.18 per elapsed machine-hour**. Both had arrived before observation began.
No non-control submission both arrived and finished in the window. Including two
A/A controls gives four results, 2.35/h and 7.5 logged turns per completed
manifest. None of the 26 sweep intervals exceeded 120 s. One other owner held
the machine for 189.88 s.

* Of 26 sweep waits, 24 have bounded kernel evidence. Median 203.91–204.56 s,
  p95 287.84–289.56 s, oldest 380.83–382.43 s. The two missing pairs leave the
  all-call upper p95 unbounded.
* No owner marker in this window establishes stale work. Its actual extent is
  unknown. [Two revision changes](../benchpress-clocks-6528-2026-12-27/FOLLOWUP.md)
  illustrate the risk. The owner kept #6506's original result despite 421.94
  inner seconds after a base change. A different head on #6559 would have
  mislabeled 725.63 s of wanted work.
* There **is** a [later explicit withdrawal](../wavefront-5238-elf-tables-2026-12-27/COLD.md)
  for #5238, after 5,685.112 s waiting for class admission. It has no recorded
  admission or cell. That interval supplies neither a machine-time saving nor
  a verdict. The [other five later runs](inputs/audit.tsv) contribute 40 turns,
  322 cells, four passes and one over-limit result. They supply templates
  for synthetic queues and stay outside the measured window.

In a [conditional replay](results/trace.tsv), give #6506 a hypothetical marker
while waiting for turn 43. Keep all 29 earlier cells, pay through entry and
skip later work. This removes **424.26 owner seconds**, including future
wrapper time. A marker halfway through that turn's first cell removes **396.15 s**
after retaining its receipt and release tail. Both comparisons still have
three wanted completions including controls, with or without retirement.
Nothing in the trace establishes another completion.

## What the synthetic queues delivered

One pass means one distinct single-driver manifest within 1% with all required samples,
published by the cutoff and strictly before a matching withdrawal. Full sweeps
and subsets count separately. A published result belongs only to its own
revision. The stricter *current* count drops even a pass withdrawn later in the
window. Over-limit reports count as completed evidence and never as passes.
The [three production readers](VERIFY.md#rebuild-the-profiles-and-audit-the-gate)
agreed on all 34 archived sets, with 27 passes, four over and three incomplete.
All 24 required retests in the complete templates ran to 25 rounds.

The [first held-out comparison](results/holdout.tsv) fixes 8,192 windows per rate,
**13,926.4 elapsed machine-hours per arm**, with the same 126,666 submissions,
outside load and idle-time accounting. Each of eight synthetic workloads has
equal weight. Percentages are probabilities of scheduling an explicit marker,
including some after completion or cutoff. They are assumptions about churn.

| Marker probability | Continue / h | Retire at cell / h | Bounded priority + retirement / h | Protected (`aged`) / h | Protected wins / ties / losses |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0% | 3.986 | 3.986 | 4.031 | 3.986 | 0 / 8,192 / 0 |
| 10% | 3.734 | 3.844 | 3.893 | 3.863 | 1,299 / 6,893 / 0 |
| 25% | 3.343 | 3.607 | 3.663 | **3.678** | 2,957 / 5,235 / 0 |
| 50% | 2.681 | 3.196 | 3.260 | 3.347 | 4,731 / 3,461 / 0 |

At 25% the protected replay added **4,662 passes (+10.0%)**. All 783,360
outside requests started no later, including 16,384 simulated nightly jobs.
Dropping the lightly constrained dedicated-machine family still gives
35,455 vs 31,898 passes (+11.2%). The later full-manifest workload alone gives
1.515 vs 1.371/h. A [capacity bound](results/bounds.tsv) puts the aggregate
ceiling for schedules preserving the reference grants at 4.160/h. The frozen
rule reaches that window's upper bound in 4,050 of 8,192 windows. There is
room between the achieved rate and the bound.

| 25% markers, same cutoff | Continue | Retire at cell | Bounded priority | Protected offline |
| --- | ---: | ---: | ---: | ---: |
| Passes | 46,555 | 50,229 | 51,017 | **51,217** |
| Still current | 42,058 | 45,294 | **45,752** | 45,671 |
| Full passes | 26,736 | 29,531 | **30,024** | 29,533 |
| Complete cc + opt pairs in the paired workload | 778 | **949** | 940 | 785 |
| Complete evidence, including over-limit | 48,254 | 52,269 | 53,027 | 53,054 |
| Turns per wanted completion | 3.652 | 3.789 | 3.757 | 3.627 |
| Mean post-marker machine s per window | 396.31 | 2.25 | 2.22 | 1.94 |
| Machine p50 / p95 s | 233 / 667 | 212 / 622 | 215 / 620 | 188 / 582 |
| Oldest served / still queued s | 961 / 819 | 955 / 841 | 953 / 838 | 1,066 / 835 |
| Admission p95 s | 3,020 | 2,409 | 2,394 | 2,607 |
| Final receipt at or after marker | 9,526 | 32 | 30 | 31 |
| Retired without final receipt | 0 | 22,019 | 21,695 | 21,511 |
| Unfinished at cutoff | 68,886 | 52,346 | 51,914 | 52,070 |
| Passes / h including drain | 3.718 | 4.317 | **4.334** | 4.307 |
| Windows losing passes / losing evidence | 0 / 0 | 42 / 35 | 55 / 53 | 0 / 0 |
| Individual reference passes missing at cutoff | 0 | 75 | 145 | 0 |
| Outside grants later, through drain | 0 | 67,993 | 76,440 | 0 |

## More passes when ordinary outside jobs can wait for their own slots

The [spare-time comparison](results/slack.tsv) uses 8,192 **new** windows
per rate, 126,531 submissions and the same elapsed hours per arm. The
original protected rule (`aged`) advances only sweeps older than waiting
outside work. The new one (`slack`) can advance a ready sweep ahead of
an older outside request if 120 s fit before the next original grant and
no nightly request is waiting. Both preserve the start of every retained
grant or move it earlier. Both need the continuing timetable through drain.
Changing only the [outcome labels or later withdrawal decisions](VERIFY.md#check-what-dispatch-can-see)
left the relevant grant sequences unchanged.

| Assumed chance of a mark | Continue / h | Aged / h | Slack / h | Slack wins / ties / losses vs continue | Capacity bound / h |
| --- | ---: | ---: | ---: | ---: | ---: |
| 0% | 3.977 | 3.977 | 3.977 | 0 / 8,192 / 0 | 3.977 |
| 10% | 3.725 | 3.862 | 3.906 | 1,653 / 6,539 / 0 | 4.070 |
| 25% | 3.338 | 3.672 | **3.777** | 3,437 / 4,755 / 0 | 4.154 |
| 50% | 2.680 | 3.338 | 3.535 | 5,265 / 2,927 / 0 | 4.231 |

With 25% markers, `slack` delivered **52,602 vs 46,491 passes** and
54,476 vs 48,232 wanted completions, with 3.595 vs 3.641 turns per
completion. All 783,360 outside grants including
16,384 simulated nightly jobs started by their original times. Passes
still current rose from 41,891 to 46,604, full passes from 26,792 to
30,599 and pairs from 777 to 791. Even excluding the dedicated family
the increase was 36,894 vs 31,834 (+15.9%). The rule reached the
[upper bound](results/bounds.tsv) in 4,576 windows. Including time to
drain the queue gave 4.311 vs 3.701 passes/h.

| 25% markers, seconds | Continue | Aged | Slack |
| --- | ---: | ---: | ---: |
| Mean service after withdrawal | 401.05 | 1.94 | 1.94 |
| Machine p50 / p95 | 232 / 665 | 188 / 580 | 171 / 612 |
| Oldest served / still queued | 963 / 849 | 1,213 / 1,017 | 1,411 / 1,229 |
| Admission p95 | 3,041 | 2,623 | 2,580 |
| Outside p95 | 714 | 612 | 650 |

Compared **directly with aged**, `slack` added 1,468 passes, with 1,359
winning windows, 6,755 ties and 78 losses. It started 159,231 outside
requests later than `aged`. Neither candidate delayed one relative to
continuing. The [longest served wait](results/tails.tsv) came in
`saturated` seed 3442. Job 4 entered its class 1,798 s sooner and received
the machine 1,050 s sooner. That first grant moved inside the cutoff.
Of 225,676 grants served by the cutoff in both `slack` and the continuing
schedule, 10,403 waited longer. The per-window p95 worsened in 1,298
cases and the oldest served wait in 1,977.

### Can another turn in reserve help?

In the [confirmation](results/confirmation.tsv) each rule saw the same
126,584 offers on 8,192 new windows with 25% markers. Holding back another
120 s before passing an older outside job (`buffer`) cut the oldest pending
wait by 612 s at the cost of 853 passes. Releasing withdrawn class positions
immediately and also using outside slack (`combined`) cost 1,019 passes
while completing 66 more pairs. Every row below retained every wanted
completion and outside grant of the continuing reference through drain.

| Policy | Passes | Passes / h | Complete pairs | Machine p95 s | Oldest served / still queued s |
| --- | ---: | ---: | ---: | ---: | ---: |
| Continue | 46,630 | 3.348 | 760 | 667 | 977 / 830 |
| Original protected (`aged`) | 51,236 | 3.679 | 767 | 582 | 1,211 / 959 |
| Earlier release | 50,577 | 3.632 | **922** | 633 | 2,131 / 1,701 |
| Spare time before outside grants (`slack`) | **52,685** | **3.783** | 779 | 614 | 1,352 / 1,541 |
| Combined | 51,666 | 3.710 | 845 | 680 | 2,131 / 1,701 |
| Extra reserve (`buffer`) | 51,832 | 3.722 | 772 | 587 | 1,211 / 930 |

## Why the safeguards matter

**Advancing work can displace a result.** The [six initial losing windows](results/witness.tsv)
lost seven passes with FCFS retirement. All seven receipts arrived after the cut. In
`dedicated` seed 93, advancing job 11 used 676.25 s of a full opt sweep
without finishing it. Jobs 24 and 25 missed by 1.16 s and 15.37 s. Bounded
priority also lost passes in 103 of 8,192 held-out windows **with no markers**.
Neither dynamic rule passes the completion guard.

**Earlier service can mean a longer queue wait.** In [the first 25% holdout](results/tails.tsv),
8,310 of 226,408 common grants waited longer. In `loaded` seed 640, turn 7
of job 3 requested 1,279 s earlier and received the machine 570 s earlier.
Its wait reached 1,066 s. Per-window p95 worsened in 553 cases, the oldest
served wait in 761. At 10% the maximum reached 1,417 s. The 600 s priority
threshold provides no wait guarantee.

**Single-driver throughput can hide a missing driver.** In the separate
[replacement chains](results/replacements.tsv), two owners repeatedly
withdrew both drivers when their next reviewed revision arrived. In 512
windows, `slack` produced 6,666 cc passes, just 522 still current and
**zero completed pairs** at the cutoff. The original `aged` policy produced
6,557 cc passes, 473 still current and also no pairs. Giving the missing
driver priority when its companion completed did not add a pair. With
the same arrivals and no owner signals all arms delivered 1,024 pairs.
Do not extrapolate a per-manifest improvement to merge throughput.

**Using more of the machine can reduce yield.** In a separate
[fresh-seed test](results/release.tsv) with 25% markers, dropping empty
appointments immediately cut mean idle time from 221 to 128 s. It shifted
work toward full opt, raising completed pairs from 793 to 925. Total passes
fell from 51,127 to 50,557 and the longest machine wait rose from 1,154 to
2,165 s. The paired objective deserves its own comparison if it becomes
the owner's priority.

The [timing sensitivity](results/sensitivity.tsv) shows gains over continuing
of 0.28–0.42/h for `aged` and 0.37–0.51/h for `slack` at 25% across the
1 h, 3.4 h and 10.2 h cutoffs. The gain
survived setup costs of 250 and 1,500 ms and both
[outside arrival assumptions](results/arrivals.tsv). These scenarios all
reuse the same archive and cannot establish the real withdrawal frequency.

No sweep in the measured workloads or synthetic comparisons exceeded 120 s.
The cold and final oversize fixtures explicitly report the indivisible exceptions.
A real policy would need owner-authenticated withdrawal, fresh evidence of
actual demand and coordination with the lock owner and
[#6269](https://github.com/buster14a/buster/issues/6269). Stop a comparison on lost
completions, starvation, any verdict difference or an avoidable long hold.
Nothing here changes the lock, admission, live commands, calibration, CPU
pinning, sample budget or 1% rule. No 9700X was used for this study.

[Methods and output fields](METHODS.md) · [Reproduce and review](VERIFY.md) ·
[Initial plan](PLAN.md) · [Frozen follow-up](FOLLOWUP.md) · [Inputs](inputs/README.md)
