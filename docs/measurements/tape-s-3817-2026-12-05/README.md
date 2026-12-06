# -S of one C file on the tape path (#3817's step 2), 2026-12-05

[buster#3817](https://github.com/buster14a/buster/issues/3817), list 3's `-S`, in
[buster#4255](https://github.com/buster14a/buster/pull/4255): the tape path writes `-S` of one C file by printing
the object it made back as assembly (`c_tape_assembly.c`). Its gates:

- **G1:** the tape path's `-S` is faster than the full pipeline's `-S` on `sqlite3.c`, Lua's units, musl's units and
  an empty unit, on the 9700X under its lock.
- **G2:** the plain `-c` compile's instruction count (`compile-count.sh`, `tools/ci/compile-instructions.txt`)
  doesn't move, or its move is stated.

Trees: base `3866c56d` (main), branch `18ac24c9` (the PR's two commits on it), each built with
`./build.sh --config Release` on the 9700X (`results/build-*.log`). Every compile below is pinned to CPU 2
(`taskset -c 2`), each step one run under `exclusive.sh` with `EXCLUSIVE_OWNER=claude-3817-S-wvj0l3`. The runs are of
2026-12-05 and, the memory's later ones, 2026-12-06.

## G1: holds on all four

`abrun.c` runs a list of compiles A, then a list B, a warm-up round and then the counted rounds, each compile spawned
in its line's directory; it prints each round's time and the medians. A is `-S` by default (the tape path), B the same
compiles with `--no-tape`, both by the branch's compiler. The lists (`lists.sh`) are the step-1 comparison's `-c`
lists turned into `-S` (`~/buster-fast-bench/compare-claude-hlhm2c/lists`: `sqlite3.c`, Lua 5.4.8's 33 units and
musl's 1,355, each with its options); the empty unit is one compile, a hundred times a round. Medians of 11 rounds
(musl 5), tape path's `-S` / full pipeline's `-S`:

| run | outputs | empty (per compile) | `sqlite3.c` | Lua (33) | musl (1,355) |
|---|---|---|---|---|---|
| `g1-*` (`measure.sh`) | btrfs, the same names for A and B | 173 / 309 us, -44.1% | 62.4 / 158.5 ms, -60.6% | 150.8 / 190.8 ms, -21.0% | 1,505 / 2,122 ms, -29.1% |
| `g1b-*` (`g1b.sh`) | btrfs, B's as NAME.full.s | 172 / 314 us, -45.2% | 53.7 / 158.9 ms, -66.2% | 79.6 / 142.9 ms, -44.3% | 1,561 / 1,987 ms, -21.5% |
| `g1c-*` (`g1c.sh`) | tmpfs (`/dev/shm`), B's as NAME.full.s | 180 / 323 us, -44.2% | 53.9 / 158.5 ms, -66.0% | 55.4 / 141.7 ms, -60.9% | 1,190 / 1,776 ms, -33.0% |

The tmpfs run is the comparison of the compilers: each corpus's rounds are within a few percent of each other.
The tape path is faster in every round of every run except two of `g1-*`'s Lua rounds (below).

On the host's btrfs (`compress=zstd:3`) the file system came into the times:

- In `g1-*` A and B wrote the same paths, and the tape path's texts are shorter than the full pipeline's for
  `sqlite3.c` and 31 of Lua's 33 units (`results/sizes.txt`; its tape count for `sqlite3.c` includes `profile.sh`'s
  second text). So each tape `-S` shortened a file B had just written (`object_write_file`'s `ftruncate`): Lua's A took
  108.9-247.8 ms a round there (slower than B in rounds 1 and 11), against 54.8 ms in the `-c` against `-S` run below,
  where each path overwrote its own text, and 55.4 ms on tmpfs; the likely cost is btrfs writing a shortened file's
  tail back first. musl's texts are mostly longer at the tape path (fixed text per small unit: `.eh_frame` as bytes,
  section labels), so only 114 of its files were shortened, and its `g1-*` was little affected.
- In `g1b-*`, each path writing its own files, Lua's rounds fell in two modes that swapped halfway: A 55 ms and B
  171-190 ms in rounds 1-5, A 80-90 ms and B 140 ms in rounds 6-11. That is the file system, not the compilers, and
  why `g1c-*` moved to tmpfs.

**Census.** `measure.sh` first ran each A list once with `BUSTER_TEST_TAPE_BAILS` (the driver writes the file only for
a unit that leaves): no unit of the empty unit's, `sqlite3.c`'s or Lua's left, and each text was the tape path's
(`.eh_frame` as a section, no `.cfi_startproc`). 291 of musl's 1,355 left, every one at `-c`'s own rules and none at
the `-S` writer's (`results/bails-musl.txt`, each unit twice: warm-up and round): 236 for an operator's precedence
clang questions, 18 inline assembly, 15 a `#pragma`, 22 others. Those units pay the path's attempt and then the full
pipeline's `-S` in A, as a default `-S` does.

## What -S adds to the tape path's compile

`cs-*` (`measure.sh`): `-c` against `-S`, both by default, in turn, outputs on btrfs, each its own files.

| unit | `-c` | `-S` | |
|---|---|---|---|
| empty (per compile) | 165 us | 172 us | +4.1% |
| `sqlite3.c` | 14.0 ms | 53.4 ms | +282% |
| Lua (33) | 37.3 ms | 54.8 ms | +47% |
| musl (1,355) | 1,165 ms | 1,485 ms | +27.5% |

`profile.sh`: `perf record` of twenty `-S` compiles of `sqlite3.c` (`results/profile-sqlite-S.txt`, by symbol; the
perf data stays on the host). About 70% of the samples are the text's printing, most of it the full pipeline's sink,
which the writer calls per record: `assembly_instruction` 18.8%, `assembly_append` 10.3%, the writer's walk
(`tape_assembly_print`) 7.4%, `strcmp` 7.9%, `strlen` 4.9%, `memmove` 4.4%, `assembly_escaped` 2.9%,
`assembly_unsigned` 2.4%, `assembly_direction` 2.2%, the registers' names 3.0%; the decoder (`x86_disassemble`) 2.8%.
The string functions are the sink's per-record lookups of spellings that depend on the record's form alone
(`assembly_mnemonic`'s up to 14 `strcmp`s against its rename table, `strlen` of every literal appended, the indirect
jmp and call, `bnd`, `mov`): a table built per form would serve both paths' `-S`.

## G2: no move

- `results/compile-count.txt`: `tools/ci/compile-count.sh check` of base against branch in the cloud session (the
  instrumented `-O0` build's profile counts of `tools/ci/compile-instructions.txt`'s compile): 23,792,663 at the base,
  23,792,662 at the branch, **+0.000%**.
- `g2-*` (`measure.sh`): on the 9700X, `measure-compile --runs 3` of `sqlite3.c`'s default `-c` (the 9700X baseline
  step's options), base and branch in turn, five rounds. Medians of the rounds' medians: **165,555,759 user
  instructions at the base and 165,555,791 at the branch** (a round's three runs spread up to about 100), 68.5 M user
  cycles at both, 13.70 and 13.84 ms wall (the rounds overlap: base 13.33-14.72, branch 13.28-14.03).

`-S` adds a callback the driver sets only for `-S` (`CTapeRequest.object_sink`), which a plain `-c` tests once.

**The wait4 peak.** In the `g2-*` rounds `measure-compile` reported a wait4 peak of 39,432-39,444 KiB at the base
and 45,164-45,176 KiB at the branch in every default run (the `--time-stages` runs about 200 KiB above both), with the
same minor faults (about 970): the branch's 5.6 MB more were pages counted without faults. It didn't come back in any
later run, and isn't the compile's memory:

- `maxrss.sh`: `maxrss.c`, a small spawner whose own memory adds nothing, ran each tree's `-c` of `sqlite3.c` in turn,
  ten rounds (`results/maxrss.txt`). The peaks rose at both trees alike over the first rounds (26.7 MB in round 1, as
  the page cache filled), then held at 39,400-39,412 KB at the base and 39,436-39,456 KB at the branch from round 5.
- `maxrss2.sh`: the empty unit by `measure-compile` and by `maxrss.c` (`results/mc-empty-*.txt`, `maxrss-empty.txt`):
  15,660 KB at the base and 15,820 KB at the branch, the same both ways, so `measure-compile`'s peak was the compile's
  own.
- `parent.sh`, `parent2.sh`: g2's `measure-compile` command again (`parent2` exactly as `measure.sh` ran it, from
  `work` with the compile's own `-o`), with the measuring process's `/proc` status read on another CPU until it exited
  (`results/parent*-*.txt`): the default runs' wait4 peaks 39,432-39,452 KiB at the base (and one run of 34,024) and
  39,468-39,488 KiB at the branch; the measuring process itself 15,948-15,952 KB at the base and 16,028-16,032 KB at
  the branch, all of the difference in its file pages (76 KB).

So the branch's plain `-c` of `sqlite3.c` peaks 40-50 KB (0.1%) higher and the empty unit's 160 KB (1.0%), the
branch's executable being 40 KB of text larger (the `-S` writer). What added the g2 rounds' 5.6 MB through all five of
their branch runs, alternating with the base's, is not found.

Before those runs, `smaps.sh`, `peak.sh` and `peak2.sh` stopped each compile under gdb, where its memory differs from a
plain run's: both trees' compiles held about 21.5 MB at `exit_group`, mapping by mapping alike, with no huge pages
(`results/smaps-*.txt`), and none freed memory before its exit (VmHWM is VmRSS at exit). Two branch runs held more:
`peak.sh`'s 39,980 KB, its process holding 4,636 KB of the executable's pages at its first `madvise` against the base's
1,000 KB; and the second of `peak2.sh`'s, 26,784 KB with 12,744 KB anonymous against 7,380-7,384 KB in the other three
(`results/peak2-*.txt`), after a different `madvise` of its arena (`MADV_NOHUGEPAGE` over 6 MB, where the others give
`MADV_HUGEPAGE` over 8 TB).

## Scripts

In `scripts/`, run in `~/buster-fast-bench/3817-S-claude-wvj0l3` on the 9700X:

- `build.sh`: the two Release builds; `lists.sh`: the lists; `abrun.c`: the A/B runner.
- `measure.sh`: the census, `g1-*`, `cs-*` and `g2-*`; `profile.sh`: the profile; `chain.sh`: both after the builds.
- `g1b.sh`: G1 with B's outputs renamed, and `sizes.txt`; `g1c.sh`: G1 on tmpfs.
- `smaps.sh`, `peak.sh`, `peak.gdb`, `peak2.sh` and `peak2.gdb`: the memory at exit, and VmRSS and VmHWM at every
  `munmap` and `madvise`, under gdb.
- `maxrss.c` with `maxrss.sh` and `maxrss2.sh`; `parent.sh` (which writes `parent-one.sh`) and `parent2.sh`: the
  peaks of plain runs.

`.err` files (the runs' standard error) held only the lock's waiting messages and are left out.
