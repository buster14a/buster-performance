# Evidence review

**REVIEW CLEAR** for the [report and evidence at bf9c681b190b9474a52987c74368db47998f26d4](https://github.com/buster14a/buster-performance/commit/bf9c681b190b9474a52987c74368db47998f26d4). Gemini 4 Neon at xhigh found no remaining corrections. The relink remains **rejected**.

Neon independently reconstructed all 10 [control rows](summary/controls.tsv), 25 [group totals](summary/totals.tsv) and 99 [positive comparisons](summary/increases.tsv) from the original download. The counts, sole vetoes, copy ranges and paired signs matched. The default replay passed on GNU Awk 5.4.2 and on a fresh Debian checkout with mawk. Requiring qualification failed as intended on both. The Debian checkout also reproduced the [controller digest](checks/hardware.sha256) and passed the offline replay with Clang 23.1.4 AddressSanitizer and UndefinedBehaviorSanitizer. Only this review and the checksum list changed to record clearance.

## Before measurement

* **An order change limited to the direct object would leave the private optimizer untouched.** Neon caught this in the proposed control. The [final patch](build/pair.patch) applies the identical move of eleven plain symbols to the direct prefix and moves only the three private optimizer definitions outside the hot regions. Moving all eleven mangled names before their private lazy-definition anchor would have displaced the other eight. The [addresses](build/sites.tsv) verify all eight stayed put along with the two startup entries. The [audit](build/audit.tsv) reports 12–22 optimizer entries crossing 64 KiB boundaries in the new control. Alignment changes the optimizer section size by −64, 0 or +64 bytes. This control is a second tuned package. A comparison cannot isolate the cost of the lexer alone.
* **A fixed position for a vetoing control could bias the comparison.** The [frozen design](PLAN.md) uses six rotations plus their specified repetition schedule. The four extra rows after 24 observations per arm form two reverse pairs. Each arm occupies each slot four or five times, with each pair in each order 14 times. No copy or arm sits in a fixed position.
* **The previous reader assumed contiguous source numbers.** The explicit [selection](focus.tsv) and launch lists now bind every index to the actual input. The [offline tests](test.c) check all 3,886 mappings and each half-fault veto independently.
* **The claim mentioned private controls.** Neon pointed out that [the preceding reader](../startup-00129-7187-2027-01-01/decide.c) also vetoed increases against both shared programs. The plan retained all four and added the new private control. The qualification fails under the private comparisons alone.

## Independent rebuild

**REVIEW BLOCKED** on [3b8914c5c0177ea1a15785ec8c55ead474d49e03](https://github.com/buster14a/buster-performance/commit/3b8914c5c0177ea1a15785ec8c55ead474d49e03) for the static audit. Neon reproduced all 48 executable hashes, then GNU Awk 5.4.2 counted 197 moved direct symbols and 3,226 optimizer symbols at private pad 0. Hexadecimal addresses such as `82e940` and `82e980` can both parse as overflowing decimal exponents. We reproduced the undercount on the same symbol rows and forced string comparison of hexadecimal fields. The [independent receipt](build/neon-rebuild.log) includes the failing and corrected audit hashes.

**REVIEW CLEAR** on [d1a7bbaae649192e30d4e2687cb0f3f7a0ff7303](https://github.com/buster14a/buster-performance/commit/d1a7bbaae649192e30d4e2687cb0f3f7a0ff7303). GNU Awk 5.4.2 and mawk 1.3.4 reproduced the two original audit tables byte for byte. The audit never runs in the measured path. All compiler images, placements, inputs and controller hashes stayed unchanged.

## Measurements and replay

Neon checked the [frozen controller](https://github.com/buster14a/buster-performance/commit/167ae13739726135df751da9fbbb2b623468cacd), ran the focus target once and independently parsed all 16 raw streams. The [hold](holds/block-00.log) started at 19:28:11 UTC on 1 January 2027 and exited at 19:28:23 UTC. The outer queue stream was empty. No busy-process or settling warning was printed. The 384 simultaneous executable copies had distinct inodes. All 2,688 launcher slots and 58,800 child receipts checked out. Both the independently reconstructed table and the [numeric sort](copies.mk) agree with all 350 decisions.

Neon compared a fresh checkout of [09d45b4986](https://github.com/buster14a/buster-performance/commit/09d45b498623f80c911bcf7a8e057c88e17625b7) with the original download, verified all 77 files in that manifest, ran the default replay and checked that requiring a pass failed. A separate fresh checkout on Debian reproduced the verdict. The [negative checks](checks/negative.log) rejected all 36 corruptions. The four control comparisons on 00162.c at pads 3168 and 3696 agree. At pad 0 only t6s was lower. We checked that distinction against the raw data and make no attribution to a specific instruction.

---
Agent session: 6b37f6f0-26c0-83ed-b924-d607c5a5307f (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:852d003f-16b6-4a3b-bb5a-292450efab7e (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
