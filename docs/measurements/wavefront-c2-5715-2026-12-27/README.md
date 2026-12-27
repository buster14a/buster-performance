# Census C2 of buster#5715: recovered, 7 of 18 faults classified

Census C2 of [buster#5715](https://github.com/buster14a/buster/issues/5715) asks which faults seeded in the
Wavefront `-O0` lowering and encoding `wf_objcheck` catches and the other `wf_gates` gates miss. The session that ran it
stopped partway, and its workspace and two local commits (`56004097ed`, `f2abed74c8`) never reached GitHub. This record
was rebuilt on 2026-12-27 from an exported transcript of that session. **C2 is not finished, and nobody holds it.**

The transcript has the session's commands, the files it wrote and its own prose. It has no command output. So the
results below are the ones that session **reported**. The logs, object hashes and checker records behind them are lost.

## Results as reported

Compiler `26024aa7ff434c8013c06b9e750b89f694c0c2c9`, 230 value fixtures. The baseline is the 13 default gates of
`wf_gates --except objcheck`. The clean compiler passed all 13, and the checker accepted all 230 objects and followed
12,150 of 12,150 functions. "Wrong" is what an independent caller ([observe.c](observe.c)) saw.

| ID | Fault | Wrong | 13 gates | `wf_objcheck` | Class |
| --- | --- | --- | --- | --- | --- |
| B1 | Branch base off by one | `r1(1)` is 4294967295, not `ULONG_MAX` | caught | caught, `branch-target`: jump into the middle of an instruction | both |
| B2 | Upper bound of a case range exclusive | `cr_int(4)` is -1, not 10 | caught | missed | baseline only |
| B3 | Case constant narrowed to a signed byte | 129 gives 5, not 3; -127 gives 3, not 4 | missed | missed | neither |
| B4 | Previous entry of a label table | `lt_changed(1, 0)` is 1, not 2 | missed | missed | neither |
| B5 | Negative displacement zero-extended from a byte | `int_name_switch(0)` is 0, not 1 | missed | caught, `branch-target` at `0x13585`: `0x13539` became `0x13639`, in another function | checker only |
| S1 | One extra word of stack | RSP mod 16 is 0 at the callee's entry, not 8; the value is right | missed | caught, the call at `0x4de` | checker only |
| S2 | Cleanup dropped before a `goto` | 16 bytes lost at the first drop; the sum is right | caught, 528 bytes over 100 turns | caught | both |
| F1 | Spill offset scaled twice | Writes 4 bytes at depth 400, where 192 is the limit; the value is right | **not recorded** | **not recorded** | open |

F1 finished, but the transcript never states either verdict. F2 was running when the session stopped. **F2, F3, R1 to
R4, Y1 to Y4 and the controls X1 to X3 have no result.**

[#6015](https://github.com/buster14a/buster/pull/6015)'s own controls ran separately: all 42 faults of 19 rules caught,
at 270 places. They are not faults of the compiler and are not in the table.

## Decision so far

C2 has no go or no-go yet. Under [the plan's rule](PLAN.md#decision-rule), a check is worth pricing only if it would
itself see a checker-only fault. Two rows qualify for a later cost measurement, if a rerun confirms them:

- **B5: the range of the displacement as written.** The label is still valid here, so a check of label IDs before
  encoding would not see it. B1 lands inside its own function, so a function-range check gets no credit for that one.
- **S1: the alignment at each call, once the stack reservation is final.**

Nothing can be said yet about frame, relocation and symbol checks. B3 and B4 are a separate finding: both fixtures
have cases that their own callers never run. All five inputs of `int_name_switch` take the default arm, and
`lt_changed` is only called with index 0. More inputs there would catch both faults without a new check.

## What was checked during the recovery

- The pin's tree is `88f62c4c5838f55b4fb26499b9b5d36a74a40844`, as the plan says.
- All 21 recipes apply to the pin, each at exactly one place. All C tools compile with `-Wall -Wextra -Werror`.
- Every probe gives its expected answer on the fixtures built by clang 23.1.8 and GCC 13.3.0, the three
  supplemental ones included: [reference-probes.tsv](reference-probes.tsv).
- **No row was repeated.** The recovery container's CPU has no AVX-512 VBMI, and the compiler refuses to start there.

## Finishing C2

The hold that kept the run on the old layout is over: #6543 merged as `afae25a2c`. Run all 21 rows again on a current
`main` instead of adding to the table above, since its evidence is gone.

1. Use a machine with the full AVX-512 set of `isa.h`. The first session expected about three hours for
   the 21 rows, one at a time.
2. Use [seeds-main.tsv](seeds-main.tsv) in place of `seeds.tsv`. It has the line numbers of `5160460ab`. In `seed.c`,
   the include to look for becomes `<buster/compiler/engine.h>`. With these two changes all 21 recipes apply there with
   the same edits. No row has been built or run there. The rows that name object offsets (B1, B4, B5, R1 to R4, Y4, X2)
   need a look at the new clean disassembly first. The 12 fixtures are unchanged.
3. Change the paths in `REPLAY.md`, `sources.sha256` and `pair.c`: `src/buster/compiler/{lower,encode}.c`,
   `src/tests/compiler/{gates,gates_values,objcheck}.c`, `src/samples/compiler/values`, and `buster-cc` for
   `buster-wf-cc`. Check that the 13 gate names in `pair.c` are still the default list.
4. Make `clean.sha256` from the clean run and commit it with the plan before the first fault. `pair.c` needs it.
5. After the runs, `session/gather.bash` checks the finished rows, and `package.bash`, `effects.bash` and
   `refsData.bash` write the `runs/` directory that [VERIFY.md](VERIFY.md) reads.

## Files

| Files | State |
| --- | --- |
| [PLAN.md](PLAN.md), `seeds.tsv`, `seed.c`, `guard.h`, `capture.c`, `observe.c`, `pair.c`, `spill.c` | As that session wrote them |
| [VERIFY.md](VERIFY.md) | As written, but the `runs/` directory it reads is lost |
| [PROBES.md](PROBES.md), [REPLAY.md](REPLAY.md) | First versions. Later edits are lost: 8 lines in the first, 16 and 14 in the second. The last ones added `spill.c`; `session/spill.bash` has its commands |
| `units.tsv`, `sources.sha256` | Made again from the pin with that session's commands |
| `seeds-main.tsv`, `reference-probes.tsv` | New in the recovery |
| `session/` | That session's scripts and notes, with its own paths. A trail, not something to run as it is |

Lost: `clean.sha256`, `runs/26024aa7f/`, all objects and logs, and the prompts and full reports of the three DeepSeek
reviews that `PROBES.md` sums up.

---
Original run: 6b3100f9-7c3c-83eb-a9da-b38d30118060 (OpenAI Codex session ID, no share URL is exposed), OpenAI / GPT-6
Recovery: [private session](https://claude.ai/code/session_01TiDLnsVM7eBppiQKEDBYii), Anthropic / claude-opus-5-6
