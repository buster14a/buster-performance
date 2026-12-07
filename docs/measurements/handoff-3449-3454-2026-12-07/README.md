# Handoff of #2924's Phase C and D work, 2026-12-07

On 2026-12-06 one Claude Code session took over, at David's direction, every open item of: #3449, #3445 and #2953
(IR and optimization); #3450 (Tier 1 and typed-stream validation; #3817's tape plan was not taken, other sessions
own it); #3451, #3452 and #3429 (x86 and assembler); #3453 and #3454 (linker and output); and #2924 Phase C's
`link-foreign --scalar`. On 2026-12-07 it handed everything off. Every issue it claimed has a comment releasing the
claim and linking here; nothing below is owned any more.

The rule throughout is #2924's: a scalar route goes only once the vector path is at least as fast at every size on
the 9700X (Release, under `exclusive.sh`), with no routing by size and no new scalar fallback; a route that no
realistic input reaches still goes, by making the vector path cover it with a test fixture; count each route's reach
first. Where the scalar route wins it stays, with the measurements recorded here and an issue for a vector form.

## Unfinished code

On [buster14a/buster](https://github.com/buster14a/buster), branch `claude/hopeful-lovelace-anjvke` (no pull request
open; it starts from main `ed4b2de1c`):

| Commit | What | State |
|---|---|---|
| `ea4dbff1c` | Import: an object has one reader (`import_object_scalar` gone) | finished, but loses 2-5% on 3 benchmark rows |
| `7116f37f5` | WIP import: fixup targets translated in the batch (o8) | passes the linker tests and ASan; g10 still loses 2-4% on 2 rows |
| `b3c51ead8` | WIP bind: a member's records joined as blocks (v5) | passes the linker tests; v5 not gated; meant as its own PR |

Their measurements, patches, profiles and scripts, and what to do next:
[`store-forwarding-3453-2026-12-07`](../store-forwarding-3453-2026-12-07/README.md). The gate of o8 against main timing
its vector reader alone (g10, finished after the handoff) puts the program row at parity but still has function
sections at 1.021-1.032 and many sections at 1.021-1.038 of main, so o8 is not yet at parity there.

Main has moved since `ed4b2de1c` (at handoff `4f365a0cf`); rebase before gating again, and gate against the new
main.

## Per issue

What this session merged is on each issue. What is left:

- **#3453** (linker inputs): `import_object_scalar` and `bind_join_records` (above); `bind_closure_exact` past 16
  blocked names (`BUSTER_BIND_BLOCKED`), not started.
- **#3454** (executable, unwind, debug, inflate): `executable_eh_frame_walk` for atoms with a personality or LSDA,
  or several CIEs (reach counted earlier on the issue; a vector reader of such atoms is designed but not written);
  `executable_reference`'s remaining blocks (undefined, TLS or IFUNC symbols, atoms past the gather limit), not
  started. `debug_row_scalar` was gated and stays (recorded on the issue).
- **#3449** (IR optimizer and verifier): `ir_check_instruction` per lane for the deferred verifier rows, not started.
  The GVN per-lane payload hash was counted and stays. The verifier's uncommon row rules as masks lost from 512 rows
  (#4317).
- **#3450** (Tier 0 and Tier 1): `tier0_validate_scalar_entries` and `tier0_validate_tables`' scalar helpers for
  functions that aren't `plain`, not started. The deep entries go with the old Tier 0 emitter, per the owner.
- **#3445** (vectorized SCCP, dead code, CFG cleanup) and **#2953** (dominator solver): claimed, not started. The
  claim comments there list what is left (the per-lane constant folds in `ir_optimize_simd.c`; the tree solver and
  the loop construction's 1.17x on `dispatch`).
- **#3451**: only `branch_sizing_worklist`, which stays (gated, recorded).
- **#3452**: the scalar operand grammar `asm_instruction`; the census and the AT&T rows' loss are recorded on the
  issue. A templates design was to be opened as its own issue.
- **#3429**: the layout relaxation merged (#4362); check whether anything on the issue is left before closing it.
- **#2924 Phase C**: `link-foreign --scalar` gated and stays; #4359 has the phases that lose.

Follow-ups this session opened, none started: #4317 (verifier rule masks), #4334 (unwind tail calls from templates),
#4356 (debug relocations one at a time), #4359 (`link-foreign` small objects), #4393 (prefetch `link-foreign`'s
section headers).

## The 9700X

Working directory `~/buster-fast-bench/3453-index-claude-fable/` on benchpress: `base` (a clone), trees `tree-*`
(git worktrees of `base`) and compilers `compiler-*` of each experiment, gate directories under `obj/` and `bind/`.
Remove the trees with `git -C base worktree remove --force` once they are no longer needed. `chain23.sh` (build `ob2`,
then gate g10) writes `chain23.status` when done. Never `pkill -f` there; kill by explicit PID, and only your own
processes.

## Drafts (`drafts/`)

Uncommitted diffs left in this session's old worktrees, each named by its worktree and base commit. All are earlier
copies of work that merged in a later form, or throwaway gates, kept only so nothing is lost:
`inline-*` (#3449's inliner splice, merged as #4323), `asm-*` and `next-*` (#3449's GVN sweep limit and its throwaway
gate, merged as #4364), `dbg-*` (#3454's unwind templates, merged as #4335), `lib-*` (#3453's library reader, merged
as #4391), `fh-*` and `main75-*` (#3453's foreign headers and symbols, merged as #4394), `twin-*` (a measurement
twin of `foreign.c` and `import.c`).
