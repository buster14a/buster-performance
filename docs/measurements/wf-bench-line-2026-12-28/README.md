# One line for wf_bench's comparisons on the 9700X, 2026-12-28

For the change of buster's `src/buster/tools/dev/bench_line.c`: which comparison gets the 9700X next.

## What was measured

**Where a pull request's time goes** (34 merged on December 28, from GitHub's timelines): a review takes 1 to 7 minutes, CI 6.5
and the merge queue 9. Changes to the compiler then wait 150 to 300 minutes between the review and the queue, for the sweep. One
example is buster#6683: cleared at 13:40, two sweeps of 42 s and about 100 s of the machine, queued at 17:29.

**The comparisons that were on the machine at 18:44 UTC** (`comparisons-2026-12-28.tsv`, from their directories: when they were sent
and when their logs were last written). The 20 sweeps that had run took 15 to 259 minutes, median about an hour, for 1 to 14
minutes of the machine. Five linker comparisons of about 100 minutes each were running or waiting at the same time.

**Who held the lock** when somebody else began to wait, 08:00 to 18:44 UTC, 115 different holds: sweeps 34%, linker
comparisons 28%, build times 15%, other runs of the sessions 20%.

**Why the sweeps waited.** Since buster#6515 one sweep of each driver and size at a time asked for the machine. The others waited
behind it. Linker comparisons, build times and the sessions' own runs had no such gate and asked each for itself. A round at the
lock took about 15 minutes, and a sweep got one hold in it.

## The model

`sim.py` has the lock, which serves requests in their order, the old gate and the new line. A day has 11 hours of arrivals: sweeps with
the holds of those on the machine, six linker comparisons of 73 holds, one comparison of build times and other single runs.
`real.py` adds traffic until the old rules give about what was measured. 200 and 150 days each, in minutes from sending to the end, median / mean /
90th percentile (`model.txt`, `model-more-traffic.txt`):

| 6 sweeps an hour, others 30% | Sweep, some corpora | Sweep, all eight | Linker comparison | Build times | Other runs |
| --- | ---: | ---: | ---: | ---: | ---: |
| Old gate | 36 / 70 / 190 | 73 / 131 / 334 | 658 / 648 / 830 | 353 / 341 / 460 | 10 / 10 / 18 |
| **The line** | **5 / 7 / 13** | **31 / 41 / 85** | **477 / 470 / 659** | **168 / 187 / 302** | **2 / 3 / 4** |

- **Everything gets faster,** the long comparisons too: jobs of equal length that take turns all end late, and one after another
  ends earlier on average.
- **Two requests at `exclusive.sh` instead of one** made each kind slower. **No turns for the longest wait** made the
  linker comparisons' 90th percentile worse (606 against 539 minutes at the lower traffic).
- **It's a model.** It leaves out CI, who comes when, and that a session may take minutes to look at its result.

## A trial

Three real sweeps in a container with a stand-in lock, sent in this order: all of five corpora, two corpora, one. A fourth process
asked the lock by itself as CI does (`trial.txt`, seconds):

- The long sweep held the machine for 96 s. Then the process that had asked at 8 s had it, then the sweep of one corpus, then that
  of two. The fourth turn went to the long sweep, which had been in line longest.
