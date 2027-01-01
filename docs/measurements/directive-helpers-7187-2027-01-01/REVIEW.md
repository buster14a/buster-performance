# Review of the directive-helper record

**REVIEW CLEAR** for [a6ed7223e9a331754a36a490e5caba8ff39d9d28](https://github.com/buster14a/buster-performance/commit/a6ed7223e9a331754a36a490e5caba8ff39d9d28). Gemini 4 Neon at [xhigh](checks/neon.json) reviewed the measured record in a fresh checkout. The review cleared the evidence and confirmed the rejection. No material finding remained. The SHA-256 of that revision’s `SHA256SUMS` was `d2033946b8f6a9b97123de9b56247761483d64ef27ebb626711abceafb31bf0d`, covering 75 files.

## Source and controls

Neon implemented the first version. Codex reviewed the boundary and integrated the corrections. Neon then checked [the final patch](build/helpers.patch) at SHA-256 `db95a833d6d81df2ecaf369277506215b19e4e330082d7f70cf6145de4f84745` against the [all-placement build](https://github.com/buster14a/buster-performance/commit/868e8a3edb4e968cd8d793b39ce9894a33a92536) before running the first screen.

| Finding | Disposition |
|---|---|
| The build host’s updated static C library changed all control hashes. | Recovered the previous archive by digest and verified both frozen programs at all eight positions plus the CRT link. [Fresh rebuild](checks/rebuild.log) |
| The initial API retired lexer wrappers and moved the optimizer’s SPMD directory cache. | Kept all 56 original exports, unchanged lexer and inline leaf sources, and the original single optimizer cache. [Import and export checks](build/audit.mk) |
| Three general entry points broke direct storage specialization. | The [failed check](review/eleven.log) identified nine, nine and three lost references. Keeping the three callers private and sharing seven lower-level callees restored the exact per-function counts. [Static comparison](SOURCE.md) |
| Neon suggested grouping startup and include symbols near optimizer entry. | That order also moved token, numeric and lookup helpers. It could alter which regions fault independently of sharing. Both arms kept their published Trial 4 orders, as [planned](PLAN.md). No alternate layout entered the screen. |
| A static map alone cannot prove how many faults a launch incurs. | Kept both the [branch targets](checks/calls.tsv) and the [observed medians](results.tsv), with no claim that the addresses alone explain the two additional faults. |

## Hardware and independent replay

Neon ran the [single locked screen](holds/block-00.log) on the 9700X. All four decisions came from the same first block. The `STOP` receipt ended compiler testing. Everything below re-reads recorded data.

* Neon checked the full 75-file manifest, verified the schedule and all child totals, and independently recalculated the 16 program medians, per-copy medians and paired signs without using the decision reader. All four rows agreed. The negative suite rejected all 19 mutations. A required pass failed as intended.
* Codex independently rebuilt the tables from the published checkout with GCC and with Clang under AddressSanitizer and UndefinedBehaviorSanitizer. Both replays reproduced the rejection. The captured file hashes on the 9700X matched the published streams.
* In the [additional copy table](checks/copies.tsv), both rejected cells have a lowest candidate copy median of 141 and a highest matched-private copy median of 139 or 140. The table also retains each program's 14th and 15th sorted observations. Run `make -sf review/copies.mk | cmp checks/copies.tsv -` here to check that table with a separate numeric sort.

The [second-host build](checks/debian.log) also reproduced all 32 staged executables byte for byte and verified the alternate CRT image with the isolated package inputs on Debian 13. It rebuilt the launcher, placement checker and controller. This only checks reproducibility of the compiler binaries. No compiler under test ran on that host.

The copy table, second-host receipt and this review were added after the reviewed revision. No trial image, raw observation, decision or stopping rule changed.

---
Agent session: 6b37d9a8-0aa4-83eb-8bb1-f2c4ac8c1063 (Codex thread ID, no private share URL exposed)
Model: OpenAI / gpt-6.3-astra

Agent session: [private session](https://app.t3.codes/threads/b3daff85-79c6-4426-92d5-e5f035648cec/mcp%3Aaece5158-f4f0-4aa8-b21f-4f5ffb656145)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
