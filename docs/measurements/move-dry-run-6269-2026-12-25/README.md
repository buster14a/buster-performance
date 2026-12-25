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
