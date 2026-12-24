# buster-ld against other linkers: mold's suite, version scripts, versioned duplicates (buster#6363)

2026-12-24, in a cloud container (4 CPUs of an Intel Xeon, 15 GB of memory). These are checks of what the linkers write.
Nothing here is a timing.

**Linkers:** `buster-ld` of the revision in `revision.txt`, which is buster#6411 to #6414 together on main `6453e1db`, and as
"main" that of `681421d5`. GNU ld 2.42, lld 23.1.4, mold 3.0.0 (`8de38c35`), wild 0.10.0, auld `d36dc614`, and bald
`14e76e6e` with `--no-incremental --cache=0`.

## The suite's links (buster#6364)

`build/compiler test-foreign-corpus --suite SUITE LINK --directory DIR` on eight x86-64 release links of mold's benchmark
suite, fetched with `tools/ci/fetch-suite.c`. `suite-logs.tar.xz` has a log for each: `LINK.log` compares `buster-ld` with
lld symbol by symbol, and checks mold's contents too. `LINK-peers.log` checks the contents of mold's, wild's, auld's and
bald's outputs.

| Link | Sections checked | Fields checked | Wrong, `buster-ld` | Wrong, others | Checks against lld |
| --- | ---: | ---: | ---: | --- | --- |
| clang-release | 63,413 of 311,224 | 684,764 of 3,513,369 | 0 | 0 (ld.lld, mold, wild, auld, bald) | 21, 0 failed |
| godot-release | 3,430 of 280,189 | 1,744,158 of 5,397,995 | 0 | 0 (ld.lld, mold, wild, auld, bald) | 23, 0 failed |
| firefox-release | 162,532 of 681,830 | 1,225,638 of 5,110,903 | 0 | 0 (ld.lld, mold, wild, auld, bald) | 21, 0 failed |
| pytorch-release | 2,608 of 324,230 | 1,126,973 of 6,701,340 | 0 | 0 (ld.lld, mold, wild, auld, bald) | 21, 0 failed |
| blender-release | 11,373 of 294,672 | 1,301,654 of 4,000,338 | 0 | 0 (ld.lld, mold, wild, auld, bald) | 21, 0 failed |
| libmergedlo.so-release | 7,447 of 313,758 | 1,919,610 of 5,692,912 | 0 | 0 (ld.lld, mold, wild, auld, bald) | 21, 0 failed |
| clickhouse-release | 121,811 of 2,755,773 | 2,909,657 of 18,040,849 | 0 | 0 (ld.lld, mold, wild, auld, bald) | 21, 0 failed |
| tensorflow-release | 171,028 of 1,847,372 | 1,849,826 of 13,355,061 | 0 | 0 (ld.lld, mold, auld, bald) | 21, 0 failed |

A field is a relocated one in a section whose place in the output is sure. wild 0.10.0 can't link TensorFlow's
(`Undefined symbol __dso_handle`).

## Version scripts (buster#6412)

`version-scripts.py SEED COUNT BUSTER_LD SHOWN CASES.tsv` makes random version scripts over six names and compares the
versions that each linker exports from a shared library, on the default number of lanes. `ld.lld` gets `--undefined-version`.
Run with the seeds 901, 902 and 903 and 500 scripts each, for both linkers:

| Case | main | #6412 |
| --- | ---: | ---: |
| GNU ld, lld and mold agree | 1,404 | 1,404 |
| ... and `buster-ld` gives the same | 697 | 1,404 |
| They disagree | 96 | 96 |
| ... and `buster-ld` gives the same as two of them | 5 | 72 |
| ... as one of them | 5 | 24 |
| ... as none | 86 | 0 |

`version-scripts.tsv.xz` and `version-scripts-main.tsv.xz` have every case: seed, verdict, script (its lines joined by ` | `),
and the exports with GNU ld, lld, mold and `buster-ld`, or a linker's error.

## Several definitions of one version (buster#6412)

`versioned-duplicates.sh BUSTER_LD` defines `f` at versions, in two objects and in one, by `.symver` or plainly, with and without
`--allow-multiple-definition`. `versioned-duplicates.txt` has each linker's exports and what a call of `f` from the library
itself returns, and `versioned-duplicates-main.txt` the same for main. main took seven pairs that the other three refuse,
wrote a version twice, and the library's own call crashed wherever `f`'s only strong definitions had versions. One difference is
left, buster#6408: where `f` has only hidden versions, the call crashes instead of being undefined.

`daemon.log` is `tests/foreign/daemon.c` on the same revision, and `sanitizers.txt` the suites under ASan and UBSan.
