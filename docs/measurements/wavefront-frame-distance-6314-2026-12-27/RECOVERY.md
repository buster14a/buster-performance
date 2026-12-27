# What was recovered, and what wasn't

The census for [buster#6314](https://github.com/buster14a/buster/issues/6314) was made on 27 December 2026 in a Codex session whose commits were never pushed. This record is rebuilt from that session's exported transcript. The export has every shell command in full and what the session told its user, but no output of a shell command, and only line counts (`+49 -6`) for changes made with its edit tool.

**Trust the numbers as reported by that session.** None of them was measured again. The tables under `data/` are lost, so nothing here lets a reader check them short of running [REPRODUCE.md](REPRODUCE.md) again. † in the text marks a link to a lost table.

## State of the files

| Files | State |
| --- | --- |
| `kit/`: decode, census, legacy, counts, partition, frame `.c` | Exact. They compile against the pin. |
| `kit/replay.patch` | Rebuilt from Git with the session's own commands. It gives tree `6d7aec42259c56bb1006826f2b553312d3fd3bb3`, as recorded. The second control's recipe gives `1881bf1b3766c10a95cbb5f0542bf543319d5d56`, also as recorded. |
| `kit/loops.patch`, `proof/seeds.patch` | Exact. Both apply to `26024aa7f` with no fuzz. |
| `kit/plans.c` | **Older version.** Two edits lost (+49 −6, +2). Compiles, but has only the first set of strategies. |
| `kit/bounds.c` | **Older version.** One edit lost (+24 −33). Compiles. |
| `kit/`: examine, minimum `.c` and `proof/compare.c` | Exact, but **don't compile**: they need the lost parts of `plans.c`. |
| `kit/loops.c`, `kit/aligned.c` | **Older versions** (+8 −1 and +72 −5 lost), and don't compile for the same reason. |
| `kit/trace.patch`, `trace-pre6485.patch`, `trace-replay.patch` | **Lost.** 34 lines in three files. See below. |
| `proof/`: abi, runtime, generated, edge-probe, emit-probe `.c`, `extra-cases.inc`, seed-build, stage, preflight | Exact. |
| `proof/endpoints.c`, `proof/guard-build` | Older versions; small edits lost (+4 −2, +4 −6 and +1 −1). `endpoints.c` works as it is. |
| `README.md` | Two passages lost (+12 −1, +17). Their results are below. |
| `REPRODUCE.md`, `CONTRACT.md` | Exact, but for the † marks. |
| `scripts/` | The session's scratch scripts, for reference. They name its paths, and some had later edits. |
| `data/` | **Lost**, all of it. |

Lost from `plans.c`, by what uses it: the plans `WINDOW256` and `GUARDED` ("First 256 locals" and "Same with four-budget guard" in the README), those for 64 and 128 locals and for six thresholds, and an `#ifndef BUSTER_EXAMINE` around `main`. `aligned.c` also needs `by_cell`. The README's "Ranked designs" gives the ranking rule exactly.

The trace writes eight little-endian 32-bit words per record on descriptor 3. REPRODUCE.md lists the record types and `kit/frame.c` is the reader, which checks every field. Two calls survive in commands: `frame_observe('F', start, r.bytes, b2.vmop_count, b2.pmop_count, b2.edge_mop_count, emit.op_count, built)` in codegen, and for sources before #6485 `frame_observe('W', i, slot_weight[order[i]], order[i], spill_slots, 0, 0, 0)` after `remap[order[i]] = i;`.

## Results from the lost passages

These come from the session's messages, its commands and the paragraphs that survive.

- **Rank only functions with at least six live static allocations.** That keeps over 97% of the projected bytes: 16,131 in radbin and 41,400 in radlink, with 71.13M and 154.70M net executions changing to short. None of Lua's 31 units with code has such a function, so its objects should stay the same.
- **With the real alignments and the old end of the frame as a limit,** the best possible within the 256-row window is 16,623 and 43,182 bytes, so the rule gets 97.0% and 95.9% of it. By executions it gets only 54.4% and 67.2% of a separate optimum (130.88M and 230.13M).
- Over locals, temporaries and colors, the aligned bound is 18,735 and 48,909 bytes. On the reconstruction of #6314 it's 7,539 and 32,232.
- The aligned solver matched exhaustive search on 36,111 observed regions and 16,384 synthetic cases.

## Checked again in the recovery

On `26024aa7f` and on main at `5160460a`, after Mod 2, on a cloud machine. No timings.

- `proof/generated.c`: its 220 cases run in the B2 execution test on `5160460a`: 27,847 functions match the IR and none differ.
- `proof/abi.c`: Clang and GCC agree as caller and callee in all four pairs. `proof/endpoints.c` passes with both. Neither was run with `buster-opt`.
- `proof/edge-probe.c`: the overflow when an address is folded into the frame happens on both revisions.
- `proof/extra-cases.inc`: `frame_end` and `frame_end_adjacent` fail in the machine interpreter on `5160460a`, while the native code matches the IR. `frame_rank` passes.

Never built: the placement itself. No compiler change existed when the session ended.
