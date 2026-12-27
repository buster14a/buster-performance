# Mod 2's move, tried before it's time

December 25, 2026, for [buster#6269](https://github.com/buster14a/buster/issues/6269), Mod 2 of
[the restructuring](https://github.com/buster14a/buster/blob/main/docs/structure.md). **This is a dry run and no receipt:** none of its commits is on GitHub, nothing
here was timed, and all of it is shown again on the revision that merges.

**What was moved:** `main` as of `7ae4aa971`, with the pull requests that were open then: #6322, #6459, #6463 and #6464. The tool moved 1,328 files and
changed the texts of 469. A second run changes nothing. The rest is by hand, in seven scripts.

| | Result |
| --- | --- |
| Machine code of the five programs, against the renamed parent | The same, with no exception allowed (`reports/code.report`) |
| Hot functions, against the unchanged parent | 23 stay where they are. The 8 of `buster-ld` start 64 bytes earlier, so its timings are needed (`reports/hot.report`) |
| Objects of the eight corpora | The same for all 1,825 units at `-O0` and at `-O2` (`reports/objects.report`) |
| Linked files, ten inputs in three ways | The same 30 (`reports/linked.report`) |
| C++'s tokens and declarations | The same for each fixture, the refused ones too (`reports/cxx.report`) |
| The linker's tests, `wf_gates`, CI's fixtures | All pass: 14 gates and 40 fixtures (`reports/gates.txt`, `reports/fixtures.txt`) |

`reports/check.txt` is what the receipt's check of #6464 said to these reports at first. It asks for what was left out: the 35 rows of `buster-ld`, the build times, the
linked files, which were made later, and one check by hand. Its lines about `refused-*` were a mistake of its own list, which the dry run found.

**Scripts,** as they ran in one container, with its paths:

- `redo.sh BASE` moves BASE: `restructure.c` with `restructure.map`, and then `hand1.py` to `hand7.py`.
- `names.patch` makes the renamed parent: 20 lines in five files.
- `code.sh`, `rest.sh` and `linked.sh` make the reports. `all.sh` runs the builds, the tests, the gates and CI's fixtures.

## Again on December 27

`main` as of `2d0e870dd`, with #6463 and #6464, the only two that are still open (`reports/second/`). `main` had grown by some 360 commits. The tool moved 1,360 files and changed the texts of 486.

**It found five things,** which the scripts here have now:

- **A mistake of the tool.** `wf_gates.c` writes a probe program with an `#include <buster/...>` in a string. The tool took that for the file's own style and wrote includes that need `-Isrc`, so neither the guide's command nor CI's built the gates. It counts only real `#include` lines now, and its self-test has the case.
- **Three new files had no place:** `wf_host_isa_test.c` becomes `src/tests/isa.c`, `wf_host_diff.c` becomes `src/tests/compiler/host_diff.c`, and `wf_scratch.h` stands beside `corpora.h` in `src/buster/tools/dev/`.
- **The first of them looks for the compiler's sources by their old names.** It scans the four new directories and `os.h` now (`hand8.py`), 75 files where it was 73. A planted unknown operation in `os.h` and a missing directory are both found.

| | Result |
| --- | --- |
| Machine code of the five programs, against the renamed parent | The same, with no exception allowed |
| Hot functions, against the unchanged parent | 21 stay. The 8 of `buster-ld` start 64 bytes earlier, and 2 of `buster-cc` 16 bytes: `wf_handle_directive` and `wf_warp_inactive_if` |
| Objects of the eight corpora, at `-O0` and at `-O2` | The same |
| Linked files, ten inputs in three ways | The same 30 |
| C++'s tokens and declarations | The same for each fixture |
| Builds, daemon and clients, 14 gates, 40 fixtures, the vector layer's test, and the Zen 5 version against the AVX2 one | All pass |

**Why `buster-cc` moves:** `wf_cc_exec_opt_cold` puts the file name of the optimizer together. `buster-opt` is shorter, so the function is 7 bytes smaller, and what follows it starts 16 bytes earlier. In the first dry run that had vanished in the padding. So Mod 2 needs the sweep of `buster-cc` too, besides the 35 rows of `buster-ld`.

**A correction:** this table said that a linker that writes one byte more is found in all 30 links. That control proved nothing. The planted linker was a script that couldn't find the real one after it had been copied, so all 30 links were only refused. A linker that is built to write another ELF flag is found
in all 30, with the harness of #6464 that gives each link an environment of its own. The harness before it called all 30 the same if `BUSTER_LD_SOCKET` named another daemon, since even a plain `buster-ld` asks that one. In the runs here no such variable was set.

`scripts/linked.sh` now plants a linker that starts. It writes one byte more, and is found in the 10 links of `buster-ld` and the 10 of the fallback. The 10 through the daemon stay the same there, since its daemon is the real one.

**A comparison that failed was taken for a good one.** `scripts/taken-over-daemon.sh` lets another daemon take over the sockets, so that the client still links after its own daemon has ended. The tool failed then, but its report still had 30 results that were the same and an end, and `receipt check` had no objection. With `167007128` of #6464 the report ends with `evidence void`, and the check refuses it.
