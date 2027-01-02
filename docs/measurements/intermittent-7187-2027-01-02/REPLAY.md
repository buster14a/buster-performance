# Reproduce the offline study

From the repository root at this record's revision, run

```sh
cd docs/measurements/intermittent-7187-2027-01-02
make replay
```

This needs Bash, GNU Make, a C17 compiler that supports `__builtin_popcount`,
libm, ordinary GNU file tools, patch, awk and xz. It uses a fresh temporary
directory, needs no Git history, network or Buster executable, and compares
the regenerated tables byte for byte. Set `TMPDIR` to a writable scratch
directory with about 150 MB free per run. To retain an unpacked run, supply an
absolute **new** directory as `out`. For example, from this record

```sh
scratch=$(mktemp -d)
make generate damage enumerate out="$scratch/result"
diff -r tables "$scratch/result/tables"
make generate damage out="$scratch/san" \
    CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all -no-pie'
diff -r tables "$scratch/san/tables"
```

## Input identity

The inputs are from buster-performance
[17d835408a81b1615703522ba4b08997b1f7bf2a](https://github.com/buster14a/buster-performance/commit/17d835408a81b1615703522ba4b08997b1f7bf2a).
The analysis uses only that revision's A000–A199 in
[startup-position](../startup-position-7187-2027-01-01/records).
It ignores the earlier 100 screens with reused IDs, P and T blocks,
traces, historical regressions and subsequent acquisitions. A sparse
checkout needs this directory, the entire startup-position record and the
three other files listed in [inputs.sha256](inputs.sha256), relative to
the parent directory. If those inputs have since changed, take those paths
from the pin in a separate checkout.

The [Makefile](Makefile) verifies that input manifest, including the original
inventory of 2,481 files, before unpacking all 1,000 A/A streams in scratch.
It reconstructs the original validator by applying the two archived patches
and the 200-screen capacity change as in the pinned Makefile. All role
lookups use the pinned list and image manifests. The [reader](reader.h)
checks order, copy rotation, identities, child and launcher receipts, totals,
ends of streams, 28,000 distinct copies and both exact launcher exceptions.
It compares 7,000 sets of ranks, 5,000 contrasts, all 200 original decisions
and the exceptions with the pinned tables. A separate awk extraction checks
all 196,000 counts in round order. Full shifts and unmodified case outcomes
must match both of the original case-risk tables for the two original rules.

## Counting placements

[study.c](study.c) and [masks.h](masks.h) compute the unmodified outcomes,
enumerate nonwrapping runs and evenly spaced phases, and count all k-subsets
two ways appropriate to the statistic. There is no resampling error.

* The median uses the three adjacent occupied fault bins. Choosing a, b and c
  launches to increment from those bins gives four new bin sizes. Count
  ranks 14 and 15 and weight by the product of the three binomial
  coefficients. The weights must sum to C(28,k). A different support fails
  the check.
* The global sum always rises by k. For the scan, extend the injection
  mask by one bit at a time, retaining counts by the last six bits and
  number selected. Discard a prefix as soon as its newly completed window
  flags. The surviving counts at length 28 must also pass the global test.
* Subtract clustered misses from all-subset misses to get scattered misses,
  except at 28 when every label describes the same mask. For fixed candidate
  and method, the controls impose ordered scalar cutoffs. The scan passes
  exactly when `max(sum(X) − 14, 4 × peak(X) − 28) ≤ sum(Y)`, where peak is
  the largest seven-round sum. Thus the sets of surviving masks are nested.
  The smallest count is the number surviving all controls. The largest is
  the number surviving at least one. No independence between votes is needed.

[enumerate.c](enumerate.c) checks this shortcut and both counting methods
without including study code. It visits all 42,484,681 distinct masks over
the four k values separately on A002 direct pad 0 and A000 optimized pad
1584. It tallies each control and both joint outcomes from individual
votes. Both examples have nontrivial scan misses at k = 14. They are
validation examples selected after computing the tables. The ordinary
replay also tests ties, both endpoint windows, a split across the endpoints
and six corruptions behind the hash check. [audit.awk](audit.awk) recounts
the alarm and miss tables from the ledgers and checks interval equations.
[tables.awk](tables.awk) formats the [control report](tables/controls.md).

## Table key

* [null.tsv](tables/null.tsv) has five flag bits and their union on each
  unmodified screen and case. [false.tsv](tables/false.tsv) gives alarm
  rates. Level and pad `all` mean a union over all five cases.
* [k07](tables/k07.tsv), [k14](tables/k14.tsv), [k21](tables/k21.tsv) and
  [k28](tables/k28.tsv) count **missed** masks per screen, pattern, case and
  rule. `case` means all five missed. `any_pair` means at least one missed.
  `invalid=1` marks a whole excluded screen.
* [miss.tsv](tables/miss.tsv) averages over screens. [given-pass.tsv](tables/given-pass.tsv)
  conditions a named control on that pair passing at baseline and both joint
  outcomes on the case passing at baseline under that method. `valid` excludes
  the two exceptions. `all` keeps them as recorded. For `scan_gain` in the
  unconditional tables, events are extra scan alarms or mean misses
  recovered by the scan, respectively. All differences use the same masks.
* [guard.tsv](tables/guard.tsv) keeps the strict win and ceiling separate.
  The five direct/optimized cases are identified jointly by level and pad.
* `rate = events / (screens × masks_per_screen)`. For a placement-invariant
  event, divide events by masks per screen to recover the number of screens.
  The sample size used in every interval is **screens**. The reported
  bounds are fractions, rounded to eight decimals. See the [plan](PLAN.md)
  for the two interval constructions.

## Local reproduction

Debian 13, Linux 6.18.64 x86-64, AMD EPYC 9V74, GCC 14.2.0
(Debian 14.2.0-19), GNU Make 4.4.1 and xz 5.8.1. The archived measurement
host is different. No timing is inferred from this replay. SHA-256 from the
default `cc -std=c17 -O2 -Wall -Wextra -Werror` build and extraction, in order

```text
f3858fc290b320894d3ee955d141a3ef38d275e4c026da9587f0e83369c4d001  study
68f134d55d6f3dfc3fd4ff0f175ed1ec337c6c1e65b1119398eadb3b547e6aa2  read.inc
6201668e9f25aef2c240189123fae91e838b3c0533a57b926ea4b05024993243  samples.tsv
```

The executable hash can depend on toolchain and source paths. The data and
tables are the portable checks.
