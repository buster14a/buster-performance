# Buster #7187 · One compiled C lexer

1 January 2027 · Disposable feasibility experiment on [Buster f52284f647](https://github.com/buster14a/buster/tree/f52284f6477a5f5e152c898d10e7bf29f80410f1)

**[Read the decision and worst placements](RESULTS.md)** · [Placement-matched control](MATCHED.md) · [Why the first attempts regressed](MECHANISM.md) · [Review and fixes](review/REVIEW.md) · [Rebuild and verify](REPLAY.md)

This is the first lexer-only slice of [#7187](https://github.com/buster14a/buster/issues/7187). [#7195 Embed](https://github.com/buster14a/buster-performance/blob/aa5ca94d29/docs/measurements/dormant-optimizer-7195-2027-01-01/RESULTS.md) is the two-lexer control. The original `buster-cc -O0` and `buster-opt -O2` set the two timing references. The experiment retains two separate readers and engine instances. It changes no Buster branch, release command, merge decision or [#6915 hold](https://github.com/buster14a/buster/pull/6915).

The extra control restores a private optimizer scanner and trains its own profile. Compare it separately from the original drivers to see the use of two flag sets and the cost of the sharing boundary.

## Evidence

| Question | Where to check |
|---|---|
| What was built? | [One patch](build/lexer.patch), [rebuild script](build/rebuild), [release hashes](build/packed.sha256), [control hashes](build/control-binaries.sha256), [reproduction](build/reproduction.log) |
| Do both routes enter the same code? | [IR source ownership](checks/ir-owners.txt), [every linked definition](checks/linked-lexer.tsv), [ELF symbols and calls](checks/packed-symbols.txt), [breakpoints](checks/packed-entry.tsv), [two-lexer contrast](checks/embed2-entry.tsv) |
| Is the plain front still fixed? | [Relocation counts](checks/front.tsv), [direct-call closure](checks/closure), [ABI](checks/abi-final.txt), [code-generation review](checks/review/codegen.tsv) |
| Which outputs match? | [Native corpus digests](checks/native), [three-route matrices](checks/matrix), [runtime objects](checks/runtime.tsv), [standard gates](checks/gates), [strict sanitizer exception](checks/review/strict-ubsan.log) |
| Did the candidate meet 1.01? | [Every sweep](tables/sweeps.tsv), [each original and repeat](tables/cells.tsv), [times and faults](tables/resources.tsv), [plain report](sweeps/packed0/report-final.txt), [optimized report](sweeps/packed2/report-final.txt) |
| What happens with one process per file? | [Startup summary](tables/tiny.tsv), [all intervals and faults](tables/tiny-cells.tsv), [extra copies](tables/supplement.tsv), [individual children](tables/file-groups.tsv) |
| Where does the extra work start? | [Counters](tables/counts.tsv), [cost per reference token](tables/cost.tsv), [batched ctest220](tables/batched.tsv), [startup event order](checks/startup-order.tsv), [fault mapping](tables/fault-attribution.tsv), [two-table test](tables/table-swap.tsv), [dynamic instructions](tables/trace-functions.tsv) |
| Can I check the calculations? | [Verification output](verified.txt), [archive index](ARCHIVED.tsv), [raw SHA-256](RAW.sha256), [current SHA-256](SHA256SUMS), [corruption tests](checks/review/negative.log) |

Run `bash tools/replay` from this directory in a Git checkout. It restores the archived evidence to temporary storage and recomputes the tables. No benchmark or compiler runs during this check.

---
Agent session: 6b375f34-4c50-83eb-9ebc-90b2ee08507c (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:ce42779f-dab7-44af-b6dc-c973751ba082 (T3 thread ID, no share URL exposed)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
