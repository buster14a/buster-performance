# Calls, conversions and switches (buster#6492, #6497, #6500; PR 6712): the tests behind the review's two points

2026-12-28, in a cloud container, both drivers. No timings here yet: the comparison on the 9700X follows once a review has cleared the pull
request.

All results are of 95214c081. The review of a18a0e808 found that calls in a body that is read late were judged by a clock for the whole unit, and that
`#pragma GCC diagnostic` was a flag that nothing took back. These scripts compare the fix with clang 23.1.4.

| Script | What it does | Result |
| --- | --- | --- |
| `heldfuzz.py` | Random orders of `int h();`, prototypes, definitions and callers that are held back, queued or expanded; half of the callers have wrong arguments. Compares what is accepted, and what valid programs print | 6,000 units, 836 of which clang refuses: no difference |
| `place.py` | 518 units with a diagnostic pragma in every kind of place, each spelling, and the command line's options; also with 3,000 functions in front through the pipeline, and in tiles of 64 tokens | one difference, wanted: more compiles within one statement |
| `batch.py` | 60 units a batch that share nine headers, some with a lone `push`, `pop` or `ignored`, on one lane, four and the default | 20 batches: each valid unit has the object that it has alone, each invalid one is refused |
| `pragrun.py` | 2,200 variants of the c-testsuite's 220 programs with pragmas between any two tokens, run | all print what they should |
| `pragfuzz.py` | The same for preprocessed files, comparing objects | nothing is refused. Where a body with a pragma takes another path to the same code, `wf_equiv` gives the verdicts that it gives without |
| `deep.py` | Static initializers 14 to 20 levels deep (buster#5607) | 756 of them. 84 valid ones that `main` refused, or gave another value, are right now, and none that was right is wrong. What is left of buster#5607 there is as on `main` |

They need `S`, a scratch directory with these files in `tools/`, `prag/` and `t/`, and take the directory with `buster-cc` and `buster-opt` below it as their first argument.

`pragfuzz.py` found the lost volatile read of `v, 1;` behind a pragma and the `always_inline` call that stayed. `batch.py` found that a
header was recorded as having no effect where its pragma changed nothing.

Instructions (Pin, one build of each) against `main` a77d13306: +0.48% for `sqlite3.c`, +0.50% for `shell.c`. The objects of the eight
corpora, 3,188 from both drivers, are the same byte for byte.
