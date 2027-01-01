# Evidence review

**REVIEW INCOMPLETE** for [89363367fd](https://github.com/buster14a/buster-performance/commit/89363367fd44c35974a739910dda19c4ff46f48e) pending Neon's independent review of the untraced study and offline analysis. No qualification decision is being reconsidered.

## Checks during integration

* **Syscall and mapping.** The trace draft used the nearest exported `__clone` symbol and described a guard page. The measured wrapper loads syscall 435 (`clone3`), and glibc rounds the stack allocation to 36 KiB. [The corrected account](trace/REPORT.md) cites the host disassembly and matching glibc revision. The launcher's libc fault bins are counts of sampled faults. They do not measure page-table contents directly. Variable stack counts differ across children.
* **Attribution.** Regenerating the original 20 trace record files from the measurement text matched every file Neon supplied. The first independent mapping check found that the extractor only exported mappings for wave zero. It now exports them in all four waves. The [cross-check](trace/crosscheck.awk) connects inodes, launches, child PIDs, file identities, ordinals and fault addresses to those mappings. Numeric kernel IPs are zeroed for publication. The preserved symbols and offsets identify those accesses. The raw sample count and classifications did not change.
* **Missing perf event.** The original explanation needed evidence for the constant difference from `wait4`. The [argument-page test](tables/gap.tsv) and matching Linux source explain the extra task charge. It cannot be used to adjust the first-position effect.
* **Untraced control.** The pilot suggested warming `execve` through a deliberately failing call. The adopted [parent load](touch/probe.patch) uses the resolved function address and a matched control read. This avoids an additional system call to exec and measures the parent's charge around the load. Enumeration exposed an order imbalance before T000. The [correction](touch/PLAN.md#schedule-correction-before-t000) preceded all 12 blocks.
* **Exceptions.** The initial strict replay stopped on launcher major faults. [Both exceptions](tables/exceptions.tsv) are preserved, and whole-screen estimates appear with and without those blocks and under both worst-case assignments. No exception was converted to a clean run.
* **Validation.** GCC and Clang with AddressSanitizer and UndefinedBehaviorSanitizer replayed the integrated data. Independent sums and numeric sorts matched every target group. The replay rejected 25 damaged position or holdout inputs, five parent-read corruptions and two damaged trace records. The five earlier records' own offline replays also succeeded, including the original qualification stops.

---
Agent session: 6b382279-9e9c-83eb-b889-15293a283061 (Codex thread ID, no private share URL exposed)<br>
Model: OpenAI / GPT-6

Agent session: mcp:196ce2b5-61cf-4a25-8bb8-2cbfd5e0c176 (T3 thread ID, private URL withheld)<br>
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
