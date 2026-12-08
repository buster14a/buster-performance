# Tape path: hexadecimal bit patterns and compile time (buster#4406), 2026-12-08

[buster#4407](https://github.com/buster14a/buster/pull/4407) makes the tape path keep clang's silence for a
hexadecimal, octal or binary constant converted to a signed type of its own width (`char c = 0xe2`), which it used to
leave as `-Wconstant-conversion` ([buster#4406](https://github.com/buster14a/buster/issues/4406)). SQLite's `shell.c`
was one such unit. This record holds the 9700X timings of three of the change's states, and the local profiles and
clang probes that steered it.

## The three runs

All three are `9700x/run.sh`: both trees built with `./build.sh --config Release` under the host's lock, then for each
input two warm-up compiles of each binary and 15 alternating pairs (`measure.sh`: the order flips each pair), pinned to
CPU 2, each counted by `perf stat -e task-clock,cycles,instructions`, one lock hold per input. `run.sh` is the third
run's; the first two differ only in its header comment, which named their revisions. `paths.tsv` has which path wrote
each object (`readelf -p .comment`) and whether base's and head's are the same bytes; `context.log` the load and busiest
processes before and after each input's hold; `binaries.sha256` the two binaries.

| run | base | head | what head is |
| --- | --- | --- | --- |
| `run1-101b65bd3` | `9af35bd99` (main) | `101b65bd3` | an int at a narrower type's edge (0x80 to 0xff, 0x8000 to 0xffff) as a `TAPE_NUMBER` marked in its text |
| `run2-91d145a72` | `9af35bd99` (main) | `91d145a72` | the same, with the raw hex byte runs and the 16-int static run taking such numbers |
| `run3-21bf89244` | `9662d4dde` (main at the PR's merge) | `21bf89244` | such an int as a token kind of its own, `TAPE_INT_PATTERN` |

Inputs: SQLite 3.53.2's `sqlite3.c` and `shell.c` with test-sqlite's `-D` options (`inputs.sha256`), the RAD Debugger
bundle's `raddbg-assets.c` (1.26 million hex bytes) and its five units (`metagen` to `raddbg`) as
`tape-claude-ky3spc/raddebugger-tape-5b0d5f6/options.sh` gives them. The first run stopped after `assets`: `metagen`'s
500 s timeout ran out while its hold waited (`run.log`).

## Results

`9700x/summarize.sh RESULTS.TSV` makes each run's `summary.tsv`: medians of task-clock, the median and quartiles of each
pair's head/base ratio, the change of the mean instructions. No compile exited nonzero.

| input | run 1: time, instructions | run 2: time, instructions | run 3: time, instructions |
| --- | --- | --- | --- |
| sqlite3.c | +0.2%, +0.28% | +0.4%, +0.28% | +0.7%, +0.25% |
| shell.c | −83.0%, −83.8% | −83.2%, −83.9% | −83.3%, −84.3% |
| raddbg-assets.c | **+723%, +2,580%** | +9.0%, +4.2% | −1.6%, +0.33% |
| metagen | | +0.1%, +0.11% | +0.5%, +0.07% |
| raddbg_server | | +0.4%, +0.12% | +1.3%, +0.07% |
| radbin | | +0.5%, +0.13% | +0.3%, +0.06% |
| radlink | | −0.1%, +0.34% | +0.5%, −0.15% |
| raddbg | | +1.2%, +1.01% | +0.7%, +0.20% |

Every object but `shell.c`'s is the same bytes in base and head in every run. `shell.c`'s base object is the full
pipeline's (the unit left on `qrfAppendWithTabs`'s `0xe2`); head's is the tape path's, which is the 83%.

- **Run 1:** the edge ints as `TAPE_NUMBER`s missed the raw hex byte runs, so `raddbg-assets.c`'s tables took the
  general initializer: 8 times as long.
- **Run 2:** with that fixed, raddbg still took 1% more instructions. `local/profile-raddbg-91d145a72.tsv` puts 5.4 M of
  the 9.2 M in the lexer (`front_number` +3.0 M, `front_lex_numbers` +1.6 M, `front_lex_number` +0.8 M: the edge ints
  left the eight-lane path) and most of the rest in `tape_cc_init_store` (+2.8 M: struct rows' fast paths took only
  `TAPE_INT`). Per-symbol changes of about ±1 M are sampling noise; the lexer's three are not.
- **Run 3:** the token kind keeps those ints in the lexer's lanes and the generator's `TAPE_INT` paths. What is left on
  `sqlite3.c` (+0.5 M instructions) is spread over functions that don't handle numbers and partly cancels
  (`local/profile-sqlite3-21bf89244.tsv`: `tape_cc_expr` −1.4 M, `tape_cc_function` +0.5 M; `front_number` +0.13 M).

## Local evidence (not timings)

On the owner's desktop, not under the 9700X's lock, so only for attribution and correctness:

- `local/profile-*.tsv`: per-symbol `instructions:u` samples of ten compiles of each binary, the 9700X's Release
  binaries copied (hashes in each file's first line). `local/profile-raddbg.sh` made the raddbg one.
- `local/clang-probes/`: 44 one-line units against clang 23.1.5's `-Wconstant-conversion` (`gen.py` writes them,
  `run.sh` compares the tape path's bail with clang's warning). On `07368194b` (the PR's head after merging main), 40
  match; the 4 others are units the path leaves where clang is quiet, and main's binary leaves them too.
- The PR's gates on `21bf89244` passed on a Develop build: `test-tape`, `test-tape --differential` (627 files written by
  the path, 0 differ), `--assembly`, `test-tape-stream` in all seven variants, `test-sqlite`.

---
Agent session: local_dbdc60b6-ca97-4ecf-a668-9eefbb600946 (Claude Code desktop session ID; no share URL is exposed)
Model: Anthropic / claude-opus-5-5
