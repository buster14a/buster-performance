# The static closure's names that the program defines too: a filter in two registers (buster#3453)

2026-12-08. Ryzen 7 9700X (`benchpress`), Release builds, every build and run under the host's lock, a hold a run.
For [buster#3453](https://github.com/buster14a/buster/issues/3453)'s last item (`bind_closure_exact`, by then
`bind_closure_queue`) under [buster#2924](https://github.com/buster14a/buster/issues/2924)'s rule: the scalar route
goes once the vector path is at least as fast at every size.

A static link's closure (`bind_closure`, `bind.c`) loads the member that defines each name a loaded member refers to,
16 references at a time. A name that the program defines and a member defines too ("blocked" here) must not load its
member. On main the closure compared each batch's references with up to 16 such names in registers, a compare a name
a batch; with more than 16 it started over in `bind_closure_queue`, a queue of members whose references were tested
one at a time against the link's symbols and the members needed so far.

The head has neither. Each such name sets a byte in a row of the names (`Bind.blocked`, 64 names a row). The rows,
every sixteenth over one another, are a filter of 1,024 bits in two registers; a batch's references pick their words by
a permute (`vpermi2d`) and their bits by a rotate (`vprolvd`), and each lane that passes loads its name's byte. A link
without such a name clears no row and tests no batch.

## Reach, counted first

`scripts/reach.sh`, in the session's container (gcc 13.3.0, glibc 2.39's `libc.a`, `libgcc.a`, `libgcc_eh.a`): of the
5,402 C files under buster's `tests/` at `f974b156`, 2,546 don't compile alone with `gcc -c -w`. Of the 2,856 that do,
2,850 define no global name that a member of those archives defines, and 6 define one (`read` and `error` twice each,
`select`, `_Unwind_Backtrace`); none defines more (`reach/summary.txt`, `reach/reach.txt.xz`). So the queue was reached
only by `test-bind`'s own rule of 24 names, and the 16 compares by links like those six.

## The builds

All on `f974b156d09b37a6280529cd88b1baa068a00f3f`; `bind.c` and `bind_benchmark.c` are the same files on the main the
pull request is based on (`6f306817`). `scripts/mkb.sh` builds each once and links it again at four other placements
of `bind_benchmark.c`'s code (`./build.sh shifts`: 64, 448, 1,024 and 2,560 bytes), so a row has five placements.
`gates/builds.txt` has the compilers' SHA-256, the host's CPU, kernel and clang.

- `cb0`: main with the benchmark's rows for these closures (`patches/cb0.patch`). The base.
- `ch1`: 16 names compared in registers as on main, and the filter for the names past them, in place of the queue
  (`patches/ch1.patch`).
- `ch2`: the filter for every such name, a bitset of the names behind it (`patches/ch2.patch`).
- `ch3`: `ch2` with a byte a name in place of the bitset's bit, and the filter folded from the bytes' rows
  (`patches/ch3.patch`). The pull request's `bind_closure` is this one, byte for byte.

## The rows

`benchmark-bind --functions 1 --discards 1`, pinned to CPU 2, `BUSTER_TEST_HOST_BUSY=0` (`scripts/gatec.sh`): for each
static runtime, a link of `main` and weak definitions of N names, and the time of its closure (the median of 21 runs
of 64 closures). The names are of two kinds:

- names that the members of a link of `main` alone refer to (778 for the static runtime, 782 for the static PIE's).
  A reference to one then loads nothing, so the closure shrinks: 441 members and 2,457 references with none, 440 and
  2,457 with one, 421 and 2,363 with 16, 407 and 2,320 with 64, and 1 member and 61 references with 256;
- names of members that link doesn't load and that its members don't refer to (4,421 and 4,420). These leave the
  closure its 441 members and only fill the filter.

A placement's value is the median of its rounds; a ratio is head over base at the same placement, and the tables give
its range over the five placements. Times are at the build's own placement.

## The result (gate `gc3`: `cb0`, `ch2`, `ch3`, three rounds)

`ch3` over `cb0` (`gates/gc3.txt`, which has the cycles' ratios and `ch2`'s rows too):

| names | of | base ns | head ns | time, static | instructions | base ns | head ns | time, static PIE | instructions |
|---:|---|---:|---:|---|---:|---:|---:|---|---:|
| 0 | none | 1,342 | 1,271 | 0.908 to 1.022 | 0.960 | 1,275 | 1,258 | 0.943 to 0.987 | 0.961 |
| 1 | names the members refer to | 1,651 | 1,583 | 0.939 to 0.961 | 0.890 | 1,666 | 1,635 | 0.950 to 0.981 | 0.890 |
| 2 | names the members refer to | 1,725 | 1,612 | 0.910 to 0.935 | 0.835 | 1,744 | 1,644 | 0.916 to 0.943 | 0.835 |
| 4 | names the members refer to | 1,866 | 1,639 | 0.848 to 0.879 | 0.751 | 1,893 | 1,706 | 0.870 to 0.901 | 0.751 |
| 8 | names the members refer to | 2,114 | 1,663 | 0.749 to 0.787 | 0.731 | 2,135 | 1,711 | 0.767 to 0.801 | 0.730 |
| 16 | names the members refer to | 2,646 | 1,886 | 0.713 to 0.735 | 0.611 | 2,663 | 1,944 | 0.705 to 0.731 | 0.610 |
| 17 | names the members refer to | 2,540 | 1,916 | 0.744 to 0.769 | 0.542 | 2,537 | 1,933 | 0.735 to 0.762 | 0.539 |
| 24 | names the members refer to | 2,542 | 1,936 | 0.754 to 0.777 | 0.546 | 2,544 | 1,962 | 0.747 to 0.772 | 0.543 |
| 32 | names the members refer to | 2,535 | 1,978 | 0.772 to 0.791 | 0.553 | 2,541 | 1,979 | 0.750 to 0.784 | 0.551 |
| 64 | names the members refer to | 2,510 | 1,946 | 0.762 to 0.777 | 0.587 | 2,546 | 1,969 | 0.755 to 0.782 | 0.587 |
| 256 | names the members refer to | 504 | 411 | 0.749 to 0.815 | 0.719 | 501 | 386 | 0.753 to 0.781 | 0.721 |
| 1 | other members' names | 1,660 | 1,597 | 0.929 to 0.964 | 0.889 | 1,662 | 1,670 | 0.975 to 1.005 | 0.898 |
| 2 | other members' names | 1,728 | 1,594 | 0.897 to 0.922 | 0.834 | 1,743 | 1,673 | 0.930 to 0.960 | 0.841 |
| 4 | other members' names | 1,922 | 1,634 | 0.828 to 0.850 | 0.744 | 1,921 | 1,684 | 0.847 to 0.876 | 0.745 |
| 8 | other members' names | 2,156 | 1,797 | 0.795 to 0.834 | 0.741 | 2,176 | 1,777 | 0.793 to 0.817 | 0.748 |
| 16 | other members' names | 2,757 | 1,809 | 0.638 to 0.660 | 0.595 | 2,777 | 1,794 | 0.623 to 0.646 | 0.599 |
| 17 | other members' names | 2,663 | 1,812 | 0.658 to 0.681 | 0.520 | 2,706 | 1,796 | 0.650 to 0.668 | 0.521 |
| 24 | other members' names | 2,683 | 1,866 | 0.666 to 0.695 | 0.524 | 2,728 | 1,820 | 0.655 to 0.670 | 0.525 |
| 32 | other members' names | 2,726 | 1,870 | 0.676 to 0.693 | 0.528 | 2,750 | 1,850 | 0.663 to 0.673 | 0.530 |
| 64 | other members' names | 2,770 | 1,859 | 0.662 to 0.672 | 0.544 | 2,806 | 1,905 | 0.675 to 0.689 | 0.547 |
| 256 | other members' names | 3,109 | 2,422 | 0.773 to 0.779 | 0.612 | 3,141 | 2,448 | 0.776 to 0.789 | 0.614 |
| 1,024 | other members' names | 4,366 | 3,766 | 0.835 to 0.888 | 0.674 | 4,384 | 3,724 | 0.840 to 0.867 | 0.676 |

Every row is below 1 at every placement, but the static PIE's row of one other member's name, whose
slowest placement reads 1.005 (0.975 to 1.005), and the static runtime's row of no name (0.908 to 1.022). Gates `gc4`
and `gc5` have those rows again, with more rounds.

Where the queue was (17 names and more), the head takes 0.735 to 0.791 of main's time when the names are ones the
members refer to and 0.650 to 0.698 when they aren't, to 64 names; where the 16 compares were, 0.623 to 0.735 at 16
names. `ch2` loses the last row (1,024 names: 0.975 to 1.032 in the static runtime, 0.998 to 1.030 in the PIE's): its
names' bitset is filled a bit a name, each waiting on the last store to its word, where `ch3`'s bytes are stores alone.

## No name, and one (gate `gc4`: `cb0`, `ch3`, nine rounds, `--blocked 1`)

`gates/gc4.txt`; `gates/gc4-rounds.txt` has every round's cycles.

| names | of | base ns | head ns | time, static | instructions | base ns | head ns | time, static PIE | instructions |
|---:|---|---:|---:|---|---:|---:|---:|---|---:|
| 0 | none | 1,339 | 1,235 | 0.878 to 1.019 | 0.960 | 1,324 | 1,239 | 0.933 to 0.972 | 0.961 |
| 1 | names the members refer to | 1,706 | 1,582 | 0.927 to 0.957 | 0.890 | 1,713 | 1,596 | 0.929 to 0.961 | 0.890 |
| 1 | other members' names | 1,710 | 1,584 | 0.926 to 0.962 | 0.889 | 1,715 | 1,639 | 0.956 to 0.986 | 0.898 |

The rows of one name are below 1 at every placement here (0.926 to 0.986).

The row of no name is the ordinary link's. There the head runs fewer instructions (32,263 against 33,606 in the
static runtime, a test a batch where main ran an empty loop's) and its static PIE row is 0.933 to 0.972 of main's.
The static runtime's row, the first of these rows that the benchmark measures, moves between runs of one build by more than the builds
differ: over a build's nine rounds its cycles range from 6,768 to 7,792 at one placement (`ch3s1024`) and from 6,841 to
9,281 at another (`cb0s2560`). By the medians of nine rounds the head is at 0.877, 0.925 and 0.984 of main at three
placements and 1.017 and 1.018 at two; by each placement's fastest round it is below main at all five (0.956 to
0.986).

## No name again (gate `gc5`: `cb0`, `ch3`, 25 rounds, `--blocked 1`)

`gates/gc5.txt`; `gates/gc5-spread.txt` has each build's fastest, median and slowest round at each placement.

| names | of | base ns | head ns | time, static | instructions | base ns | head ns | time, static PIE | instructions |
|---:|---|---:|---:|---|---:|---:|---:|---|---:|
| 0 | none | 1,318 | 1,258 | 0.940 to 0.992 | 0.960 | 1,304 | 1,251 | 0.933 to 0.968 | 0.961 |
| 1 | names the members refer to | 1,689 | 1,606 | 0.943 to 0.952 | 0.890 | 1,704 | 1,609 | 0.937 to 0.951 | 0.890 |
| 1 | other members' names | 1,695 | 1,609 | 0.943 to 0.951 | 0.889 | 1,707 | 1,660 | 0.960 to 0.979 | 0.898 |

With 25 rounds the static runtime's row of no name is below main at every placement too: 0.941 to 0.991 by the
medians' cycles, 0.961 to 0.972 by the fastest rounds'. So is every other row of this gate (0.933 to 0.979).

## What lost

`ch1` (gate `gc2`, two rounds, `gates/gc2.txt`; at its own placement only, since the host's disk filled while its
placements were built): slower than main in 41 of the 44 rows (1.05 to 1.28), also from 17 names up, where main's
queue ran, since main's queue at 17 names (2,540 ns in gate `gc3`) was already faster than main's 16 compares at 16
(2,646 ns). It was faster with 256 names the members refer to (0.87 and 0.85) and in the static PIE's row of 1,024
names, where the base read 7,553 ns in that gate against 4,384 in `gc3`. So the compares went too.

## Files

- `gates/`: `gcsum.py`'s tables of each gate, `gc4-rounds.txt`, `gc5-spread.txt`, `builds.txt`.
- `logs-gc2-gc5.tar.xz`: every run's output (the benchmark's whole text) and each gate's status file.
- `patches/`, `scripts/` (`mkb.sh`, `gatec.sh`, the chains that ran them, `gcsum.py`, `reach.sh`), `reach/`.
