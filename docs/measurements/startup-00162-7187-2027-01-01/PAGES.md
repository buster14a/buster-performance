# Which page faulted on 00162.c?

**Both relinks moved the first instruction of `wf_warp_inactive_if` back by 0x1ea0 bytes (7,840).** This cost one instruction-fetch fault at pads 3168 and 3696. At pad 0 the same move stayed within one 64 KiB window. The lower median for t6s there came from the distribution of launches, with no corresponding saving in the fixed image.

[Original counts by value](history.tsv) · [Perf streams](trace) · [Every fixed address and IP](sites.tsv) · [Trace accounting](events.tsv) · [Breakpoint hits](entries) · [Executed calls](branches.tsv) · [High-address events](high.tsv)

## The two high placements

The [input](https://github.com/c-testsuite/c-testsuite/blob/5c7275656d751de0e68b2d340a95b5681858ed07/tests/single-exec/00162.c) contains two `#ifdef INVALID` blocks. With the macro absent the lexer skips inactive text. A separate [entry probe](entries/00162-t6s-3168.log) on the shared relink at 3168 shows the following sequence. Addresses in the tables are hexadecimal.

1. `wf_src_arena_copy_str_cold` at `6d55f0` already faulted in the `6d0000` region during startup. This is fixed event 21 in that [trace](trace/00162-t6s-3168.log).
2. `wf_lex_hash_warm` reached `wf_handle_directive`. The macro lookup entered `wf_is_macro_defined_src` at `6b8c80`, fixed event 40. Its address also moved, but the lookup still brought in the same window.
3. At `6d4510` the call in `wf_handle_directive` returned to `6d4515`. Its target changed from `6d0c30` to `6ced90`. At fixed event 41, **both the fault address and the IP are `6ced90`**, the entry instruction `push rbp`. This was a fetch of code on the 4 KiB page at `6ce000`. A stack write by that instruction would have a different fault address.
4. The next relevant call at `6cf1c5` went to `wf_skip_dir_line_end_fast` at `6ce270`. This second entry shares the first one's page here. It still needs coverage if only the first function moves. The [old program](entries/00162-t5s-3168.log) executed both functions too. The absence of a fault on the old entries does not imply skipped work.

| Pad | Side | First startup touch, t5 and t6 | Skip entry t5 → t6 | Faulting t6 page | Line-end entry t5 → t6 |
|---:|---|---|---|---|---|
| 3168 | shared | 6d55f0 | 6d0c30 → 6ced90 | 6ce000 | 6d0110 → 6ce270 |
| 3168 | private | 6f55f0 | 6f0c30 → 6eed90 | 6ee000 | 6f0110 → 6ee270 |
| 3696 | shared | 6d5980 | 6d0fc0 → 6cf120 | 6cf000 | 6d04a0 → 6ce600 |
| 3696 | private | 6f5980 | 6f0fc0 → 6ef120 | 6ef000 | 6f04a0 → 6ee600 |

The file-backed executable segment is aligned to 64 KiB. Linux can install page-table entries for neighboring resident pages on one minor fault (fault-around). At 3168 the shared startup and old skip addresses are on different 4 KiB pages within `6d0000–6dffff`. Only the startup access faulted. At 3696 the two new skip-path entries straddle a 4 KiB boundary inside `6c0000–6cffff`. Again only the first access faulted. The private direct code is displaced by exactly `20000`. Its corresponding earlier window is `6e0000–6effff`. These boundaries describe the observed mappings on this host.

The [eleven-function move](../startup-00129-7187-2027-01-01/build/order.patch) took earlier definitions out from in front of the conditional helpers. The [private order](../relink-qualification-7187-2027-01-01/build/pair.patch) did the same in its direct code. Both compared pairs use unchanged objects. Comparing each side with its own t5 build isolates the layout effect. Changes to private optimizer placement do not explain this direct path. There were **zero** optimizer text faults in the direct traces.

Across all eight diagnostic launches per image and placement, each t4 and t5 program had 13 direct text faults at both high pads. Both t6 programs had 14. They all had four read-only or header faults and 59 BSS faults. Removing exactly the skip entry from t6 restores t5's ordered file-backed window sequence and all BSS fault addresses on each side. [The reader](trace.c) checks every fixed address and IP on every repetition, including repeated BSS addresses.

## Why only t6s read 79 at pad 0

| Build | Skip entry | 79 | 80 | 81 | Original median |
|---|---|---:|---:|---:|---:|
| t4p | 6efef0 | 3 | 21 | 4 | 80 |
| t4s | 6cfef0 | 8 | 16 | 4 | 80 |
| t5p | 6efd90 | 10 | 11 | 7 | 80 |
| t5s | 6cfd90 | 6 | 20 | 2 | 80 |
| t6p | 6edef0 | 8 | 18 | 2 | 80 |
| t6s | 6cdef0 | 15 | 10 | 3 | 79 |

The three count columns come from the [original uninstrumented launches](../relink-qualification-7187-2027-01-01/raw/00-f0-0.log). Only t6s had 15 observations at 79, placing both ranks 14 and 15 there. Its four copy medians were 80, 80, 79 and 79. Every build reached the same minimum, 79. By comparison, the entire range moved from 78–80 to 79–81 across the two high placements taken together.

At pad 0 **all six programs faulted at the skip entry**. The first touch of the shared startup region at `6d4750` does not cover either `6cfd90` or `6cdef0`. The same holds for the private addresses two windows higher. In all 48 diagnostic launches the fixed count was 77 (14 text, four read-only or header, 59 BSS). Each had two pre-exec events and a one-fault excess of child `wait4` over recorded perf events. Only the zero to two high-address events varied. Their visible user instructions are stack accesses, including the initial call at `540009` and the store at `5407cc` in t6s. Kernel IPs are masked.

That spread is consistent with variable stack placement under ASLR. The earlier uninstrumented launches did not record addresses. We cannot assign one of their counts to an exact high address or identify the unsampled fault. The diagnostics have different absolute counts and never enter a median. There is no evidence for a shared-only code-page saving at pad 0.

---
Agent session: 6b38047c-5b00-83eb-872c-813a08a06056 (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:852d003f-16b6-4a3b-bb5a-292450efab7e (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
