# `wf_objcheck` on the corpora's objects (buster#5837)

Counts from a 4-CPU cloud container on 2026-12-22, buster at `dd1e6eb` with the branch of #5837 merged into it. No 9700X
run and no throughput claim: no compile runs the checker, and the engine's sources are unchanged.

| Objects | Count | Fail | Functions | Followed | Not followed |
| --- | ---: | ---: | ---: | ---: | ---: |
| `buster-wf-cc` (gate) | 1,719 | 0 | 12,061 | 12,060 | 1 |
| `buster-wf-opt -O2` (gate) | 1,719 | 2 | 12,068 | 11,990 | 1 |
| clang `-O0` | 2,002 | 3 | 10,953 | 10,937 | 1 |
| clang `-O2` | 2,002 | 3 | 7,425 | 7,374 | 12 |
| gcc `-O2` | 1,994 | 19 | 7,489 | 4,928 | 423 |

The functions of an object that fails count as neither. The gate's inputs are SQLite, Lua, musl, c-testsuite, RAD's
`raddbg_main.c` and the value fixtures. The clang and gcc rows are `compile.sh`'s: the same without RAD, with SQLite's
shell, and with the value fixtures' harnesses. `other-compilers.tsv` has every line that is not a pass.

- **Two Wavefront defects found:** buster#6006 (a packed bit-field's access goes past the struct, on both paths; the
  two `-O2` failures) and buster#6009 (stale bytes in `.shstrtab` in a batch compile).
- **clang's failures are in valid code:** a jump table whose impossible entries lead to the function's end
  (`execvp.c`, `lgc.c`), and inline assembly that pushes registers and calls (two harnesses).
- **gcc's failures** are loops that probe the stack page by page, calls of a local function that needs no alignment, and the
  same two harnesses. Most functions that are not followed are in `.text.startup` and `.text.unlikely`.
- **Seeded faults:** 39, of all 19 rules, at 260 places in `shapes.c`'s two objects: all rejected by their rule.
- **Corrupted objects:** 5,600 copies of small objects with 1 to 4 changed bytes (some cut short) under ASan+UBSan. The
  first 2,800 found a wild write in the checker, fixed before this record; all 5,600 then ran clean.
- **Time:** the gate took 11.5 s, 4.8 s of them in the checker with both paths at once. The whole `wf_gates` run took 180 s
  up to that gate.

`gates.txt` is the full run, in which the gate failed on buster#6009. The gate then compiled the value fixtures one in a
process, and it, `opt` and `san` passed on the same engine (11.5 s, 14.0 s and 13.4 s).

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnugAJAWZrC8xDHiDwV)
Model: Anthropic / claude-opus-5-6
