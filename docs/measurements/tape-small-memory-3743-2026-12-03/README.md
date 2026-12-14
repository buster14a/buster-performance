# A small unit's fixed memory on the tape path (the 9700X)

buster#3743: the identifier table's first slots in the front heap's huge page, the tape's first room of two windows, and grown identifier tables in huge pages. Release builds for `znver5`, timed under the 9700X's lock on CPU 2. The change is [`ident3.patch`](scripts/ident3.patch) against main `7d4764aa` (`main2`); the pull request's commit adds the guide's text to it.

The host: AMD Ryzen 7 9700X, Linux 6.18.50-2-lts, transparent huge pages `[always]` with defrag `[madvise]`, clang 23.1.1 ([binaries.txt](9700x/binaries.txt) has the sweeps' executables' hashes). The inputs: the 9700X's corpus `preprocessor-391e729af658` (musl, `sqlite3.c`, `shell.c`, CI's headers and predefines), Lua 5.4.8, and the RAD Debugger at `5b0d5f6` with its tape options. The limit of what this shows: the gains depend on whether the host has huge pages at hand, and it had them in the first sweep and not in the second.

## Where a small unit's cycles went

[`prof1.sh`](scripts/prof1.sh) at main `5368b18b` ([prof1.log](9700x/prof1.log), [counts](9700x/prof1/)): a static program that does nothing ([`nothing.c`](9700x/prof1/nothing.c)) takes 58 K user cycles and 119 K of the kernel's; an empty unit with musl's options ([`empty.c`](units/empty.c)) 313 K and 777 K, 97 page faults; musl's `printf.c` 564 K and 954 K; Lua's `lapi.c` 5.55 M and 1.72 M; `sqlite3.c` 63.9 M and 4.9 M; [`prof4.sh`](scripts/prof4.sh) the RAD Debugger's five units ([prof4.log](9700x/prof4.log), [profiles](9700x/prof4/)). From the parent's side ([`prof2.sh`](scripts/prof2.sh), [prof2.log](9700x/prof2.log)), the median of 400 spawns is 201.5 µs for the empty unit and 47.0 µs for the program that does nothing. [`prof3.sh`](scripts/prof3.sh) sorts the empty unit's 90 recorded faults by address ([prof3.log](9700x/prof3.log), [profiles](9700x/prof3/)): the executable's text 11, read-only data 8, relro 9, data and bss 12, baked tables 4, the break 6, the stack 12, other mappings, the arena's spans among them, 28. Clearing pages (`clear_page_erms`) takes the most of its kernel cycles, 9%.

A counting build ([`census3.patch`](scripts/census3.patch), against `5368b18b` with the first form of the change behind environment switches: `BUSTER_TAPE_CENSUS` prints each span's resident pages and the heap's use by 2 MB region, `BUSTER_TAPE_IDENT_SPAN` keeps main's layout, `BUSTER_TAPE_NO_FRONT_HUGE` takes the heap's huge pages away):

- [prof5.log](9700x/prof5.log) ([files](9700x/prof5/)): the spans' resident pages, the heap of huge pages or not, and a count of each. Without the heap's huge page the empty unit took 45 K fewer cycles and every larger unit more: `printf.c` 8 K, `strlen.c` 30 K, `lapi.c` 0.43 M, `metagen_main.c` 2.1 M.
- [prof8.log](9700x/prof8.log): the table's first slots in the heap or in their own span, with and without the heap's huge pages. The empty unit's heap held 1,310 KB in main's layout and 1,569 KB with the table in it; `lapi.c`'s 1,878 KB and 2,137 KB, past its first huge page.
- [prof9.log](9700x/prof9.log): the heap of each Lua unit and of every third musl unit in ten directories, in both layouts (KB, 2 MB regions touched). With the table in the heap, 21 of the 34 Lua units cross into a second huge page, and none of the 277 musl units.
- [prof10.log](9700x/prof10.log): 375 units in main's layout (Lua's 34; every fourth musl unit, 334; the RAD Debugger's five; `sqlite3.c` and `shell.c`): names, the tape's high-water count, its room, the heap's KB, and whether the tape wrote the object. The tape held at most 46,958 tokens (`raddbg_main.c`), 40,203 in Lua (`lvm.c`), 18,300 in musl (`iconv.c`), 19,137 in `sqlite3.c`, against a room of 98,304. musl's heaps held 1,312 to 2,060 KB, with a median of 1,402.

## A/B of the first forms

[`ab1.sh`](scripts/ab1.sh), each unit A B B A, each run a `perf stat -r` of 10 to 300 compiles, the objects compared. The changes below are of user and kernel cycles, the means of the two runs of each build:

- [ab1.log](9700x/ab1.log): the table in the heap alone ([`ident.patch`](scripts/ident.patch)): `printf.c` -4.8%, `strlen.c` -5.0%, `qsort.c` -3.0%, `lvm.c` -0.4%, `metagen_main.c` -0.5%. The empty unit's and `lapi.c`'s first B runs took 126 and 242 faults a compile, their second 95 and 198; the second runs alone are -7.3% and +0.6%. `sqlite3.c`'s second A run took 9.4 M kernel cycles a compile, against 5.3 M in the other three.
- [ab2.log](9700x/ab2.log): with the tape's room at two windows and grown tables in huge pages ([`ident2.patch`](scripts/ident2.patch)): the empty unit -5.1%, `printf.c` -4.3%, `strlen.c` -5.3%, `qsort.c` -3.6%, `lapi.c` -1.7%, `lvm.c` -1.1%, `metagen_main.c` -1.9%, `sqlite3.c` -0.05%.

## Sweeps of eight placements

`./build.sh shifts --config Release DIR c_tape.c 0 528 1056 1584 2112 2640 3168 3696` for `main2` and `ident3` ([`bp-prep.sh`](scripts/bp-prep.sh)). Each set's whole run is one `perf stat` of [`runset`](scripts/runset.c), which spawns the compiles one after the other; at each placement A B B A, each run its own hold of the lock.

**m1, with huge pages at hand** ([`measure.sh`](scripts/measure.sh), [summary](9700x/m1/summary.txt), [rows](9700x/m1/rows.txt)). Rounds: the empty unit 1,000, every fourth musl unit (334) 6, Lua's 34 10, the RAD Debugger's five 4, `sqlite3.c` 40. User and kernel cycles, the mean of the placements' ratios and their range:

| set | user + kernel | user | kernel |
| --- | ---: | ---: | ---: |
| the empty unit | -8.43% (-9.27% to -6.44%) | +0.71% | -11.63% |
| musl, 334 units | -2.75% (-3.15% to -2.26%) | -0.07% | -6.25% |
| Lua, 34 units | -1.22% (-1.92% to -0.82%) | -0.08% | -4.04% |
| the RAD Debugger, 5 units | -1.65% (-2.33% to -1.15%) | -0.58% | -8.46% |
| `sqlite3.c` | +0.19% (+0.01% to +0.51%) | +0.13% | +0.92% |

**m2, with no huge pages at hand** ([`measure2.sh`](scripts/measure2.sh): `runset2` also prints its elapsed time; rounds 300, 3, 3, 2 and 20; [summary](9700x/m2/summary.txt), from [`measure2-report.sh`](scripts/measure2-report.sh) rerun with musl's true count of compiles). Every huge span fell back to base pages ([thp-state.txt](9700x/thp-state.txt)), so the heap's first page was of base pages too:

| set | user + kernel | elapsed | a compile, before and after |
| --- | ---: | ---: | ---: |
| the empty unit | -2.04% (-2.75% to -1.45%) | -1.87% | 225.1 and 220.8 µs |
| musl, 334 units | -0.42% (-0.90% to +0.09%) | -0.56% | 732.5 and 728.4 µs |
| Lua, 34 units | -0.29% (-1.05% to +0.12%) | -0.53% | 1,294.7 and 1,287.9 µs |
| the RAD Debugger, 5 units | +0.05% (-0.37% to +0.36%) | -0.13% | 23.08 and 23.05 ms |
| `sqlite3.c` | -0.05% (-0.50% to +0.57%) | -0.11% | 12.99 and 12.97 ms |

**m3, `sqlite3.c` alone** ([`measure3.sh`](scripts/measure3.sh), [summary](9700x/m3/summary.txt)): `main2`, `ident3`, and `ident4` ([`ident4.patch`](scripts/ident4.patch): a large unit keeps its table's own span), forty compiles a run, the builds in order and back at each placement, while the host's kernel cycles jumped between 5 and 18 M a compile: `ident3` -0.21% user cycles, `ident4` -0.39%. m1's +0.13% is the placements' noise, and the pull request keeps the simpler form.

## Correctness

- [gates.log](9700x/gates.log) ([`gates.sh`](scripts/gates.sh)): `test-tape --cross-check` on `ident3` ([log](9700x/gate-test-tape.log): "2 units grew their tables"); CI's two differentials on both builds, with CI's ceilings and floors: of `tests/`'s 5,199 files the tape wrote 540, 509 of them silent, 31 differ; of c-testsuite's 220 it wrote 198, all silent. The verdict lists differ only in order: sorted, they are the same ([gates-sorted.txt](9700x/gates-sorted.txt)).
- [objs.log](9700x/objs.log) ([`objs.sh`](scripts/objs.sh)): every unit compiled by both builds, the same exit status, output and object bytes: Lua's 34 plain and `-g`, musl's 1,337 units and a quarter of them with `-g`, the RAD Debugger's five plain and `-g`, `sqlite3.c` and `shell.c` plain and `-g`, and the 5,199 C files under `tests/` with CI's corpus options. None differ.
- [asan-test-tape.log](9700x/asan-test-tape.log): the pull request's head built with `BUSTER_SANITIZER=address` (ASan, UBSan and bounds): `test-tape --cross-check` passes under CI's sanitizer options, leak detection on, its two units growing their tables. (The pull request's own CI runs no sanitizer row; the merge queue does.)
- [grow-gdb.txt](9700x/grow-gdb.txt): test-tape's two new units ([`idents.c`](units/idents.c), [`tape.c`](units/tape.c)) under gdb: `idents.c` grows the identifier table three times in both builds; `tape.c` grows the tape once with the change and not before (`front_tape_grow`'s first call is the tape's first room). Both builds write the same objects.

## Files

- [scripts](scripts/): the patches (`census3.patch`, `ident.patch` and `ident2.patch` against `5368b18b`; `ident3.patch` and `ident4.patch` against `7d4764aa`), the build, A/B, sweep, gate and object scripts, `runset.c` and `runset2.c`, and the profiling scripts `prof1.sh` to `prof10.sh` (`spawn.c` times a process from its parent for `prof2.sh`; `prof6.sh`'s kernel call graphs; the `perf record` data stayed in `/dev/shm` and was removed, its reports are kept).
- [9700x](9700x/): the logs named above, the profiles' reports (`prof1/` to `prof6/`), and the sweeps' `perf stat` files, lists and rows.
- [units](units/): the empty unit and test-tape's two growth units.
