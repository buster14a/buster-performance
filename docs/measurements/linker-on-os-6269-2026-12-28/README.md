# The base and the linker on `os.h` (buster#6269, Mod 3c)

December 28 and 29, 2026, in a container with 4 CPUs, with the pinned clang 23.1.4. `outputs.txt`, `rows/` and the table are of buster `7d8d218d0`, seven
commits on `main` at `02ab6632c`, where Mod 3b has merged. `same-code` ran one step before, on `a3f797e10`, which differs in a test, a check of the build and the module table. The pull request has the same seven on `0ec2b18bc`, which differs in one tool (#6933) and its guide.
`faults-candidate-linker.txt` is of an earlier head, `106cdcf50` on 3b's `c3c141776`.

**The question:** the base and the linker call the system only through `os.h` now. Does `buster-ld` still write the same files, and when may timings of it
be used again for another `main`?

| | |
| --- | --- |
| Ten inputs, each linked by `buster-ld`, by a `buster-ldc` that has only the daemon, and by one that starts `buster-ld` (`outputs.txt`, by `wf_bench --linker outputs`) | All 30 files are byte for byte the parent's |
| `buster-cc`, `buster-opt`, `buster-cxx` and `buster-ldc` against the parent | The same code, by `same-code --strict`. `buster-ld`'s own code changes, so it is timed after the review |
| All of `correctness.tests` in the merge queue's four rows, Release at `-O3` with TSan, ASan and UBSan, MSan, and without a sanitizer (`rows/`) | 19 commands each, none failed. With a sanitizer the one that links buster with its own linker is skipped, as in CI |
| What else only the queue runs: the linker's fuzzer with its three entries, the C compiler's fuzzer for AVX-512 and for AVX2, and `wf_gates` in full for both | All pass |
| ASan with UBSan, TSan and MSan at `-O1`, on the earlier parent `b6bc16ba7`: `test-lanes`, `test-link`, `test-inflate`, `test-zstd`, `test-executable`, `test-import`, `test-foreign` | All pass. TSan had `race:executable_pool_frames` suppressed, which was buster#6628 and on that parent too. The row above has no suppression, since #6685 has fixed it |

**The rows found two tests that hadn't followed the change,** both before the pull request: `src/tests/lane_resources.c` read `errno` after a refused reservation, where `arena` only keeps the
error in `arena_failure` now, and the fingerprint of `src/tests/app/main.c`'s shared declarations was the old one. The programs that ship had nothing wrong.

## When old timings still hold

`candidate-linker.sh BUSTER TIMED PARENT CANDIDATE INPUTS NOW` decides whether the timings of a finished `wf_bench --linker` still hold for a candidate and
the `main` that it would be merged into. The candidate's own harness makes the comparison anew, and the eight timed executables, `wf_bench` and the inputs'
sources have to have the hashes that were timed. The 9700X is asked for the hash of what it would link now. It takes about a minute, and nothing is built,
linked or timed there.

`faults-candidate-linker.sh BUSTER PARENT CANDIDATE INPUTS WORK [CASE...]` asks it about two pairs whose timings hold and about nine that it has to refuse,
about six minutes:

| Case | Answer |
| --- | --- |
| The same two commits, built again at another place | Still holds |
| A change of the C compiler that both sides have | Still holds |
| A change of the linker that both sides have, that the parent alone has, that the candidate alone has | Stale, and it names the sides |
| Another constant in the harness, one more byte in an input's source, another hash of what was linked | Stale, and it names which |
| A manifest that lacks an executable, a comparison that never timed, a candidate that doesn't contain the parent | It can't say |

All eleven answers are right (`faults-candidate-linker.txt`). The first run of it planted `sh_size != 1` behind a check that the size is a whole number of entries. clang drops that, so "still
holds" was the right answer there, and the script plants 240 now.
