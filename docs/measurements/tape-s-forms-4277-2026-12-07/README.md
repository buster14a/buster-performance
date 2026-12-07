# -S: a table of what each form prints (#4277), 2026-12-07

[buster#4277](https://github.com/buster14a/buster/issues/4277) in
[buster#4411](https://github.com/buster14a/buster/pull/4411): `assembly_output.c`, which both `-S` writers call per
instruction record (the full pipeline's sink and the tape path's `c_tape_assembly.c`), looks up what a record prints
of its form alone in a table with a row per form (`AssemblyForm`, `assembly_form`): the AT&T mnemonic for each operand
kind (the form's own or an index into `assembly_renames`) and its length, the suffix letters, the indirect, `bnd`,
move, immediate, VEX and spelling flags, and the operand count. The C driver's executable has the table baked
(`assembly_forms_initialize` in `buster_baked`, #590); any other process fills a row at its form's first record. A
register's name is an eight-byte token the process keeps per class and number
(`assembly_register`). Literal appends take their length at compile time, and an append is a masked 64-byte load and a
store into room the text holds ahead on its arena (`assembly_room`, `assembly_bytes`). Its gates:

- **G1:** `-S` texts byte-identical, the tape path's and `--no-tape`'s, on `tests/`, c-testsuite (also `-g --tape`),
  musl, SQLite and Lua; `test-assembly-output` and CI's "Hold the tape path's -S text to its -c object" pass.
- **G2:** the tape path's `-S` faster on `sqlite3.c`, Lua 5.4.8's 33 units and musl's units, and the full pipeline's
  `-S` of `sqlite3.c` too, on the 9700X under its lock.
- **G3:** the plain `-c` count (`tools/ci/compile-count.sh`) doesn't move, or its move is stated.

Trees, each a `git archive` of the base with a patch from `patches/` applied:

- **base:** `ed4b2de1` (main).
- **head:** the PR's two commits, `31598f50` and `d9f6728d`, the table baked: `head-bake.patch`, SHA-256
  `f4af015ab36ffedb7f9cca62962cbb417f1081675df32c0abbdead17f2ae383c`. Its `src/` changes are `git diff ed4b2de1 d9f6728d
  -- src`'s; only the docs' wording changed after it was measured.
- **first head:** `31598f50` alone (`git diff ed4b2de1 31598f50`'s changes), the table filled by each process at a
  form's first record: `head.patch`,
  `d25d9bdb821e576d4fcd3f2576a81395f60950259fa51a563a031afd44dd945b`.
- **experiment:** the head with the bytes the printer builds (a number's decimal or hexadecimal digits, a token of up
  to 7 bytes) stored straight into the text's room from registers rather than built in a buffer that an append reads
  back: `head-final.patch`,
  `79040ef04c196d91efd0aeebf2a2ac9604fcd5e7adc9441262be16e66dd58374`. Not kept; step 3 says why.

## G1: identical

`scripts/g1.sh` (cloud session, Release builds of both trees, `scripts/lists.tar.xz`'s `g1-lists`): each list's
compiles run by the base and then by the head, the tape path's way as listed and the full pipeline's (`--no-tape`, any
`--tape` left out), each way in one directory that both compilers use in turn (a `-g` text's `DW_AT_comp_dir` names
it), then every text and exit status compared (`results/g1.txt`; `results/g1-head.txt` is the first head's, with the
same result):

| list | compiles | tape path | `--no-tape` |
|---|---|---|---|
| `tests/` (every `.c`, no options: 2,663 texts, the other 2,690 exit non-zero at both) | 5,353 | identical | identical |
| c-testsuite `single-exec` | 220 | identical | identical |
| c-testsuite `-g --tape` | 220 | identical | identical |
| musl's units | 1,355 | identical | identical |
| `sqlite3.c` | 1 | identical | identical |
| Lua 5.4.8's units | 33 | identical | identical |

The `-lean` lists are `tests/`, musl and Lua with an explicit `--tape`, which compiles on the driver's small stack
arenas (#3743: 64 KB of text, 128 KB of scratch). There 26 units differ, all in one direction
(`results/g1-lean.txt`): the base leaves them to the full pipeline for want of scratch ("no memory for the code's
records", `results/lean-bails-base.txt`, by `BUSTER_TEST_TAPE_BAILS`) and the head keeps them on the tape path, its
text the same as the default tape text of the unit; the head needs no scratch for the table, which is baked or the
process's, and none for a register's name (`results/g1-lean-head.txt`: the first head, the same 26). Every head text of those lists is its unit's default tape text or its `--no-tape`
text. An earlier draft that pushed a per-unit table (about 290 KB) on the scratch arena left those units and more;
this list found it.

CI's tape check (`scripts/tapecheck.sh`, `tools/ci/correctness.tests`'s commands on the head;
`results/tape-check.txt`): clang assembles every tape `-S` text into its `-c` object on `tests/` (602, one left to
the full pipeline as before: two symbols of one name), c-testsuite (198), c-testsuite `-g --tape` (198), musl (1,141)
and `sqlite3.c` (1), 0 failures. `test-assembly-output --cross-check` passes at both
(`results/test-assembly-output-{base,head}.txt`, the same 321 checks and 4,474 forms against GNU as) and its
c-testsuite run at the head: 440 of 440 compiles reassembled by GNU as into `-c`'s object and run
(`results/test-assembly-output-c-testsuite-head.txt`).

The baked table and the lazy one print the same: the head's `-S` texts and those of its executable before the bake
(`compiler.link`, every row filled at its form's first record) are identical on `sqlite3.c`, Lua's 33 units and
c-testsuite's 220 with `-g --tape`, 254 compiles (`results/baked-unbaked.txt`). `test-baked-tables` passes at the base,
the first head, the head and the head's `compiler.link` (`results/test-baked-tables.txt`): the section grows from
9,197,888 to 9,281,479 bytes, built twice the same, nothing written outside it.

## G2: holds on all five

On the 9700X: the base tree and the head each built with `./build.sh --config Release` under the lock
(`results/build-{base,baked}.log`, 101.8 s for the head; the executables' SHA-256 in `results/compilers-baked.sha256`).
`scripts/g2b.sh` runs `abrun2` once under the lock per corpus and way, pinned to CPU 2 (`taskset -c 2`), with
`EXCLUSIVE_OWNER=claude-4277-s07rqu`: each round runs the list with both compilers in turn, the first of them
alternating by round, after a warm-up round that isn't counted. Each side writes its own texts on tmpfs
(`/dev/shm/claude-4277/SIDE/CORPUS-WAY`), so no file one wrote is the other's; the lists (`lists.tar.xz`'s `lists`) are
#4255's (`../tape-s-3817-2026-12-05`), with `-S` by default (the tape path) or `--no-tape` (the full pipeline). Each run
waited for another session's run to release the lock and then held it alone (`results/g2b-*.err`). Medians, base /
head, and the median of the rounds' head/base ratios (`results/g2b-*.txt`):

| run | rounds | base | head | head/base | rounds head faster |
|---|---|---|---|---|---|
| `sqlite3.c`, tape path | 21 | 59.1 ms | 35.5 ms | 0.603 (**-39.7%**; 0.593-0.716) | 21 of 21 |
| `sqlite3.c`, `--no-tape` | 11 | 163.2 ms | 134.7 ms | 0.825 (**-17.5%**; 0.722-0.916) | 11 of 11 |
| Lua (33 units), tape path | 21 | 53.9 ms | 42.3 ms | 0.783 (**-21.7%**; 0.774-0.800) | 21 of 21 |
| Lua (33), `--no-tape` | 11 | 140.1 ms | 126.3 ms | 0.898 (**-10.2%**; 0.880-0.913) | 11 of 11 |
| musl (1,355 units), tape path | 9 | 1,143.0 ms | 985.0 ms | 0.864 (**-13.6%**; 0.854-0.866) | 9 of 9 |

The last round's texts of each run are identical between the sides (`results/g2b-identity.txt`) and so are their sizes
(`results/g2b-sizes.txt`: 7,955,159 bytes for `sqlite3.c`'s tape text, 8,425,463 for its `--no-tape` text, 11,822,375
for musl's).

`perf stat` of 15 tape `-S` compiles of `sqlite3.c` (`results/stat-{base,head,baked,final}.txt`; `baked` is the head,
`head` the first head):

| tree | instructions | cycles | task-clock |
|---|---|---|---|
| base | 950.8 M | 307.5 M | 58.60 ms |
| first head | 551.6 M | 183.3 M | 37.35 ms |
| head | 542.2 M | 176.4 M | 34.60 ms |
| experiment | 548.0 M | 175.5 M | 34.54 ms |

The first head, whose processes fill the table at each form's first record, was measured the same way
(`scripts/g2.sh`, `results/g2-*.txt`, `results/build-head.log`, `results/compilers.sha256`): `sqlite3.c` 58.6 / 35.5 ms
(0.604), its `--no-tape` 163.0 / 136.6 (0.834), Lua 54.0 / 48.6 (0.902), Lua `--no-tape` 140.6 / 134.4 (0.960), musl
1,144.8 / 1,124.7 (0.982). Filling cost what baking saves on many small units: every unit is a process, and a row's
suffix rule scans every form for the mnemonic's other forms, so `assembly_form_fill` was 8.1% of Lua's tape `-S` and
7.3% of musl's (`results/profile-head-{lua,musl}-tape.txt`), and `strcmp` another 2.0% of each. Baked, neither shows
(`results/profile-baked-{lua,musl}-tape.txt`).

The gain still follows how much of a unit's compile is the text's printing: most for `sqlite3.c`'s 7.9 MB of text,
least for musl, whose 1,355 small units spend most of their time outside the printer, and some of which leave the tape
path at `-c`'s own rules (291 in #4255's census) and print through the full pipeline's sink.

## Where the head's -S spends its time (step 3)

`scripts/profile.sh` (base, first head) and `scripts/profile-baked.sh` (head): `perf record -F 20000` of 20 tape
`-S` compiles of `sqlite3.c` under the lock on CPU 2, by symbol (`results/profile-{base,head,baked}.txt`), and
`perf annotate`'s per-line summary of the hot printers (`results/annotate-*.txt`). Shares of the cycles:

| symbol | base | head |
|---|---|---|
| `__strcmp_evex` | 15.41% | under 0.2% |
| `tape_assembly_print` | 8.70% | 15.24% |
| `__memmove_avx512_unaligned_erms` | 8.54% | 0.31% |
| `__strlen_evex512` | 6.92% | under 0.2% |
| `assembly_instruction` | 6.33% | 17.16% |
| `assembly_append` | 5.93% | not listed (its appends are `assembly_bytes`, inlined) |
| `x86_disassemble` | 3.83% | 6.29% |
| `__strncmp_evex` | 2.56% | under 0.2% |
| `assembly_escaped` | 2.21% | 2.07% |
| `assembly_unsigned` / `assembly_signed` | 2.17% | 5.01% |
| `assembly_direction` | 1.93% | not listed |
| `assembly_plain_bytes` | 0.82% | 3.50% |

The strings the base compared per record (each form's mnemonic against the renames, its siblings for a suffix, its
syntax's operand spellings) are gone; what's left of the printer is the work per record. Within it:

- **`assembly_bytes`' masked load and store** (`assembly_output.c:221`) carries 18.5% of `assembly_instruction`'s
  samples and 82% of `assembly_signed`'s (`results/annotate-baked-*.txt`). Most are appends of bytes the printer has
  just built in a small buffer (a number's digits): a 64-byte masked load of bytes the core stored moments earlier,
  which the store buffer can't forward from narrower stores. The experiment stored those bytes to the text from
  registers instead, and the hot line left the profile (`assembly_signed` 0.82% of the cycles, the line 2% of
  `assembly_instruction`'s samples: `results/profile-final.txt`, `results/annotate-final-*.txt`), but the time didn't
  follow: against the head, on the same corpora (`scripts/g2c.sh`, `results/g2c-baked-*.txt`), its tape `-S` took 0.9959 of the head's on `sqlite3.c` (14 of 21 rounds faster), 0.9913 on Lua (13 of 21) and 0.9951 on musl
  (6 of 9), for 1.1% more instructions (`results/stat-final.txt`). The out-of-order core hides the stall behind the
  next record's work, so the change isn't kept. Against the base it holds the same gains as the head
  (`results/g2c-{sqlite,lua,musl}-*.txt`) and prints the same texts (`results/g2c-identity.txt`).
- **`memmove`** fell from 8.5% to 0.3%: every append under 64 bytes is now a masked load and store into room the text
  holds ahead (`assembly_room`).
- **`tape_assembly_print`'s binary search** (`tape_assembly_record_at`, `c_tape_assembly.c:497-509`) is 28% of its
  samples, about 4.3% of the cycles: a branch's target looked up among the function's records, per branch. The targets
  could be found for a whole function at once by merging the sorted targets with the records; that is the tape
  writer's own work, outside this issue.

What stays scalar per record, and why: the operand loop, the appends and the decimal numbers depend on each record's
form, operands and lengths, and each record's bytes go where the previous record's end. A vector printer needs many
records at once: each record's length first, then its bytes at its length's prefix sum, the text cut into chunks on
lanes, which the sink's header leaves to a later stage. On the head, the per-record work is `assembly_instruction`
17%, `assembly_signed` 5% and `assembly_plain_bytes` 3.5% of `sqlite3.c`'s tape `-S`; the experiment above shows that
taking the built bytes' load back out of the appends doesn't move the time on the 9700X.

The musl and Lua profiles (`results/profile-baked-{lua,musl}-tape.txt`, one pass of each list) show the
printer at 4.3% (Lua) and 1.3% (musl) of the cycles for `assembly_instruction` and 3.4% and 0.9% for
`tape_assembly_print` on the head.

## G3: no move

`results/compile-count.txt`: `tools/ci/compile-count.sh check` of base against head in the cloud session (the
instrumented `-O0` build's profile counts of `tools/ci/compile-instructions.txt`'s compile): 22,162,263 at both,
**+0.000%**. A plain `-c` prints no text; the change is in code only `-S` runs.

## Files

- `patches/`: the trees' patches against the base, named above.
- `scripts/`: `g1.sh`, `tapecheck.sh`, `abrun2.c` (the A/B runner), `build-{base,head,baked,final}.sh` (the 9700X
  builds of the base, the first head, the head and the experiment), `g2.sh` (base against the first head), `g2b.sh`
  (against the head), `g2c.sh` (against the experiment, and the head against it), `profile.sh`, `profile-baked.sh`,
  `profile-final.sh`, and `lists.tar.xz` (the G2 lists and G1's `g1-lists`).
- `results/`: the outputs named above; `*.err` and `*.out` are the runs' standard error (the lock's waits) and
  `*.log` their exit statuses.
