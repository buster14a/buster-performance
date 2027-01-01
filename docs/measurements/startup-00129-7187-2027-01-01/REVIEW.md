# Evidence review

**REVIEW CLEAR** for [0c0dd331979d33149b0e88d3a7be35a9ef9f824d](https://github.com/buster14a/buster-performance/commit/0c0dd331979d33149b0e88d3a7be35a9ef9f824d). Gemini 4 Neon at xhigh checked the published revision after the corrections below. All findings from the first review are resolved. This clears the four-case evidence only.

Neon verified the exact 89-file manifest (SHA-256 `a4299216c262bd543e83192cc34fb3177c90a03e3a3340319314d76d83b6d5da`), regenerated the page map with GNU Awk and independently replayed the record. The original measurements, binary hashes and decision were unchanged. Neon's Clang 23.1.4 sanitizer check and Codex's fresh GitHub checkout with GCC and sanitized Clang 22 reproduced the tables. Only this review and the manifest were updated to record clearance.

## Before the screen

Gemini 4 Neon at [xhigh](checks/neon.json) reviewed the four-arm design, independently counted the 64 frozen traces and challenged the proposed order. Codex prepared the attribution and the single relink. The [plan, controller and image digests](https://github.com/buster14a/buster-performance/commit/26797eca586a7483d1fc5136a18d2395ec13dc13) were published before the first candidate launch.

| Review point | Resolution |
|---|---|
| Adding a fifth position inside each row would break the original four-way neighbour balance. | Put t6s in the candidate position and append t5s after each complete row. Keep 28 fresh observations and four independent copies per arm. Disclose the fixed fifth slot. |
| A positive half-fault, a duplicate copy or a bad fifth receipt must never pass. | Use integer middle sums for all four comparisons and reject aliased images and inodes. An offline fixture before the screen checked ties and a half-fault against each arm. The [published corruption suite](checks/negative.log) also covers the fifth slot. |
| The earlier helper trial kept the order file fixed, but moving unrelated startup code would confound the explanation. | Identify first faults with addresses and IPs. Check the subsequent paths with breakpoints. Select only functions entered in the three regions on both pads. Relink the same objects once and report all incidental crossings. |
| An early layout simulation predicted a 64-byte shift of optimizer entry at 1056 and 3168. | The simulation missed padding reclaimed before the first moved function. Both links and a [complete section and symbol comparison](build/audit.mk) show zero shift at all eight pads. The actual optimizer entry at 3168 stays at `6d5780`. |
| The direct path, conditional directives and private comparator could have different exposure to the new order. | All [crossings](build/crossings.tsv) are reported by entry and last byte. The original private controls remain frozen. No claim is made for conditional-only files, a new matched layout for the private compiler, or the direct path. |

## Hardware and independent arithmetic

Neon relinked on a second machine and checked all eight new executable hashes and the 32 frozen hashes. Neon ran [the candidate trace](holds/trace-after.log) and [the screen](holds/block-00.log) exactly once each on the 9700X. The one-minute load averages at entry were 1.00 after waiting for another job. The host lock reported no busy process or slow settle. These are counts, with no speed interpretation.

Neon independently verified the launch order, copy identities, sums and all four results. Codex checked the [host digests](checks/hardware.sha256), [per-copy medians](checks/copies.tsv), all [paired counts](checks/pairs.tsv), and the ordered low-address projections. The two local replays of these data with GCC and Clang 22 (AddressSanitizer and UndefinedBehaviorSanitizer) agreed. The readers rejected 24 damaged screen records and eight trace changes.

The most recent private median for 00168.c is 187, compared with 187.5 for t5p in [the previous trial](../directive-helpers-7187-2027-01-01/results.tsv). A comparison against that historical value would give a misleading half-fault gain. The simultaneous private deltas are both zero.

## Initial review and corrections

**REVIEW BLOCKED** on [6f61066bdce226c2e2a83a37c8aba3ad3b2a610e](https://github.com/buster14a/buster-performance/commit/6f61066bdce226c2e2a83a37c8aba3ad3b2a610e). Neon verified all 89 files, the arithmetic, both sets of traces, all scope limits and the offline replay. The static ELF map generator failed with GNU Awk. The following corrections concern replay alone.

* **Map generation.** The original variable `func` is a keyword in GNU Awk. Codex reproduced the parse error and renamed it `fn`. The [corrected recipe](build/map.mk) produced identical [sites.tsv](sites.tsv) with GNU Awk 5.4.2 on the independent links and mawk 1.3.4 on Debian. Both SHA-256 values were `35d46dc42ea4e2be1df520e6f8503e271acd0e0a76d33d7b58ac233fff1dbeb6`.
* **Diagnostic receipts.** The outer Makefile checked each image hash. The trace reader now checks the header against its own arm and pad manifest too. It verifies four distinct inodes and their reuse in the second cycle for each image. The three added mutations exercise a substituted hash, a repeated inode and a changed inode on reuse. The five-program screen already checked all 20 copies in each placement.
* **Attribution and links.** The Codex session exposes GPT-6. The earlier directive trial has its own model attribution. The toolchain and license links resolve in the published repository, where the full sibling records and license files are present.

---
Agent session: 6b37ec77-f700-83eb-8f9a-ca218e392072 (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:b24093d5-1f1e-4310-baa7-e514ef032897 (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
