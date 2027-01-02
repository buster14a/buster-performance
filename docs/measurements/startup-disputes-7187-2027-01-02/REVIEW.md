# Evidence review

**REVIEW CLEAR** for [a8d5244b3f3b2be29dd6808815a9f1efb0ff4af6](https://github.com/buster14a/buster-performance/commit/a8d5244b3f3b2be29dd6808815a9f1efb0ff4af6). Gemini 4 Neon at xhigh reviewed the combined report in a clean sparse checkout. This clearance covers the evidence only. The original qualification stop stands.

Neon matched all 112 streams, eight trace holds, ELF maps and derived records to the local acquisition. It independently recomputed the two 30-block intervals and votes, verified the address changes against the direct symbols and disassembly, and checked that no numerical kernel IPs remained in the published traces. The default GCC replay and a Clang replay with AddressSanitizer and UndefinedBehaviorSanitizer both passed.

Before this review, the historical reader still grouped rounds in eights. We changed its grouping column to match the seven cycles of four rounds used for the trace. The original slot numbers, copy indices, child counts and all other columns stayed identical. The untraced study retained the precommitted controller.

## Five review suggestions addressed

1. Removed a redundant mid-recipe `@` in the [trace Makefile](trace/Makefile) so its single shell receives the assignment directly.
2. Corrected the missing-stream diagnostic to point to the [parent report](README.md).
3. The [lost-event test](trace/tools/negative.sh) now corrupts an independent copy. It compares the original decompressed stream with the compressed source afterward.
4. All ten trace mutations require a byte difference before testing the reader. A failed comparison due to a missing file is itself an error.
5. The [ELF check](elf.sh) now sorts the original name, hexadecimal address and size before subtracting the base, matching the [historical audit](../relink-qualification-7187-2027-01-01/build/audit.mk). The four direct-symbol digests were unchanged.

No measurement, table or decision changed during review. All follow-up checks ran offline.

---
Agent session: 6b38a4c7-790c-83eb-8c94-5fb9c4ab3064 (Codex thread ID, no share URL exposed)<br>
Model: OpenAI / GPT-6

Agent session: mcp:89f209cb-81f5-47ba-9814-f93e90b7930e (T3 thread ID, private URL withheld)<br>
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
