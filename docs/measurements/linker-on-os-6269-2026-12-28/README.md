# The base and the linker on `os.h` (buster#6269, Mod 3c)

December 28, 2026, in a container with 4 CPUs, with the pinned clang 23.1.4. The head is buster `106cdcf50`, seven commits on Mod 3b's `c3c141776`. It
isn't a pull request yet: when 3b has merged, it goes onto that `main`, and everything here is shown again there.

**The question:** the base and the linker call the system only through `os.h` now. Does `buster-ld` still write the same files, and when may timings of it
be used again for another `main`?

| | |
| --- | --- |
| Ten inputs, each linked by `buster-ld`, by a `buster-ldc` that has only the daemon, and by one that starts `buster-ld` (`outputs.txt`, by `wf_bench --linker outputs`) | All 30 files are byte for byte the parent's |
| `buster-cc`, `buster-opt`, `buster-cxx` and `buster-ldc` against the parent | The same code, by `same-code --strict`. `buster-ld`'s own code changes, so it is timed after the review |
| ASan with UBSan, TSan and MSan at `-O1`: `test-lanes`, `test-link`, `test-inflate`, `test-zstd`, `test-executable`, `test-import`, `test-foreign` | All pass. TSan had `race:executable_pool_frames` suppressed, which is buster#6628 and on `main` too |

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
