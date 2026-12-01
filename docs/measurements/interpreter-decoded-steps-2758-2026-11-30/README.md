# The interpreters' decoded steps (buster#2758, third part), 2026-11-30

These are measurements for buster branch `claude/sweet-goodall-e6i0gk`, whose pull request says "Part of #2758". They were taken with its change at `a6aa7db4`, on main `cde94d26`. The pushed commit is `a2e3eebb`, the same change rebased onto main `dfa7a467` (no interpreter file changed there), and was rechecked with a plain build.

The issue is that c-testsuite's `00040.c` (8 queens by brute force, 3.48 billion interpreter steps in its three forms) sets the wall time of "Compare c-testsuite's typed streams, SSA and strict Tier 1 programs". That command is the costliest of the vector sanitizer rows: 427.7 CPU-s on 4 CPUs under MSan, and second under TSan (554.8) and ASan (279.6).

The earlier parts took out MSan's runtime calls ([`interpreter-call-path-2758-2026-11-14`](../interpreter-call-path-2758-2026-11-14)) and a step's instrumented state ([`interpreter-steps-2758-2026-11-18`](../interpreter-steps-2758-2026-11-18)). This part decodes once what the steps worked out again at every step. The PR's description lists the changes.

## Contents

| Path | What |
|---|---|
| `scripts/forms.sh` | Each form's CPU seconds for `00040.c` alone: `perf record -F 1000 -e cpu-clock:u`, samples per child process. |
| `scripts/measure.sh`, `scripts/final.sh` | For each build, main and the branch alternating: `00040.c` alone and CI's command on the 220 programs (`BUSTER_PARALLEL_CPUS=4`), each with GNU time's wall, user and sys. |
| `scripts/interp-tests.sh` | The interpreters' commands from `tools/ci/correctness.tests`, one line each with its exit status. |
| `runs/summary.txt` | Every timed run, in the order it ran. |
| `runs/forms.txt` | `forms.sh` for main and the branch under each build. |
| `runs/timestamped-command-*.txt` | CI's command with each output line's time since its start, for main and the final code. |
| `runs/*.time`, `runs/outputs/` | Each run's GNU time line and full output. `$SCRATCH` stands for the session's work directory. |
| `profiles/final-*.txt` | `perf report --sort pid,sym` of the `forms.sh` runs. In each, the forms are the three busiest pids, in fork order: memory, SSA, typed. |
| `profiles/msan-command-without-00040-symbols.txt`, `profiles/msan-one-program-callgraph.txt` | Where the command's other 219 programs spend their time under MSan. |
| `explore/forms-by-state.txt` | Each form's CPU at each intermediate state of the branch, with the two regressions found along the way. |
| `explore/msan-op-compare-chain.txt` | The MSan build's shadow code for the hoisted `op == C` compares, from the state without the early table load. |
| `tests/` | `interp-tests.sh`'s results with the final code under each build. |

## Setup

- **Host:** a 4-CPU cloud container (Intel Xeon @ 2.10 GHz, AVX-512, Linux 6.18.44) with CI's toolchain (clang 23.1.4).
- **Builds:** `BUSTER_HOST_ARCH=vector [BUSTER_SANITIZER=memory|address|thread] ./build.sh --config Release`, the vector rows' configuration. MSan uses `-fsanitize-memory-track-origins=2`.
- **Binaries:** main's were built from `cde94d26` before the change (TSan's in a clean worktree of it). The branch's are the PR's code without the new test fixture, which only `test-ir-interpreter` runs.
- **Conditions:** nothing else ran beside a timed run.

Every run gave the same results:
- `00040.c`: steps 1,350,907,667 / 1,086,721,021 / 1,044,385,698 (memory, SSA, typed), and its expected output in every form and both native builds.
- The 220 programs: 220 passed and 440 native builds passed. Each run's per-program lines (status, functions, instructions, phis, failures and every form's steps) were identical to main's, byte for byte, under every build.

## Wall time

Medians of three runs (two under TSan), main and the branch alternating:

| Build | `00040.c` alone, main | branch | change | CI's command, main | branch | change |
|---|---:|---:|---:|---:|---:|---:|
| MSan | 55.42 s | 39.32 s | −29% | 64.48 s | 50.88 s | −21% |
| ASan | 38.54 s | 28.18 s | −27% | 40.54 s | 30.79 s | −24% |
| TSan | 90.82 s | 55.18 s | −39% | 100.21 s | 69.26 s | −31% |
| none | 19.83 s | 16.68 s | −16% | 20.26 s | 16.34 s | −19% |

CI's command's CPU (user, medians): MSan 215.7 → 173.8 s, ASan 115.7 → 95.0 s, TSan 317.4 → 230.1 s, none 51.7 → 40.6 s.

## Each form's CPU

`00040.c` alone, from `forms.sh` (one run each):

| Build | memory form | SSA form | typed form |
|---|---:|---:|---:|
| MSan | 56.5 → 39.4 s | 38.5 → 30.1 s | 50.6 → 38.9 s |
| ASan | 40.6 → 29.4 s | 27.5 → 22.4 s | 30.7 → 25.3 s |
| TSan | 92.8 → 52.4 s | 66.1 → 42.4 s | 82.7 → 54.9 s |
| none | 18.1 → 14.0 s | 12.6 → 10.6 s | 20.2 → 17.0 s |

## Where the command's time is now

The command's output was timestamped line by line, for the final code (head7, the PR with its test) and for main. Lines come out in the items' order, so `00040.c`'s line marks when it and every item before it had ended; the items before it end within the first 5 s. Files are `runs/timestamped-command-*.txt`.

| Build | `00040.c` ended, main | command ended, main | `00040.c` ended, branch | command ended, branch |
|---|---:|---:|---:|---:|
| MSan | 61.07 s | 67.39 s | 43.87 s | 54.34 s |
| TSan | 96.02 s | 97.36 s | 62.32 s | 67.29 s |
| ASan | 42.35 s | 43.77 s | 31.24 s | 33.08 s |

- **MSan:** `00040.c` no longer sets the command's wall time. The command is bound by its CPU over its 4 CPUs: the branch's MSan runs took about 190 CPU-s (user plus sys), a floor of 47.5 s against 50.9 s of wall.
- **TSan:** `00040.c` now ends 5 s before the command.
- **ASan:** `00040.c` still ends close to the command's end. The branch's run took 115.6 CPU-s, a 28.9 s floor against 32.9 s of wall. Starting `00040.c` first (it is the 40th item) could save at most about 3 s there.

Without `00040.c`, the other 219 programs barely run the interpreters under MSan (`ir_interpret` is 0.5% of their samples). About 58% of their CPU is MSan's `memcmp`/`bcmp` interceptors (`__sanitizer::mem_is_zero`, `__msan_test_shadow`, `__memcmp_evex_movbe`), called from `tier1_select_initialize`. Each strict Tier 1 compile's process (two per program) builds Tier 1's BURS tables there, since a sanitizer build isn't baked. `tier1_select_burs.c` dedupes states by a linear `memcmp` search, and the interceptor scans both ranges' shadow on every call. `profiles/msan-one-program-callgraph.txt` has the call chain.

## The two regressions on the way

These appear in `explore/forms-by-state.txt`:
- **MSan, IR forms 18–38% slower (head1).** The decoded record's `op` was never used as an address before about 30 hoisted `op == C` compares, so MSan gave each exact shadow arithmetic and a spill (`explore/msan-op-compare-chain.txt`). The columns' code had looked up `ir_operand_table[op]` first. MSan checks an address's shadow, and the GVN and jump threading clang runs after its pass then fold the later compares' shadow away. The branch keeps that load (head2 onward).
- **TSan, IR forms 43–60% slower (head4).** TSan makes each load a call into its runtime. The record's seven fields read one by one were more calls than main's five columns, whose two tables TSan doesn't instrument, being constant. Two words read whole fixed it (head5). The same packing of the typed entry's kind and class made the typed form slower under MSan (head5 quiet rerun), so the branch keeps them as bytes (head6, the PR).
