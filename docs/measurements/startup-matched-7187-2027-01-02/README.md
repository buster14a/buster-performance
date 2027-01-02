# The post-exec stack explains every paired difference on 00162.c

**All 56 matched pairs reconciled.** On the Ryzen 7 9700X the four images each incurred 76 compiler-image faults on every launch. The launcher contributed two faults in each child. Each `wait4` count exceeded its perf count by one. Only the stack after exec varied. No pair had an unexplained difference.

**Keep t7s stopped.** These traces found no repeatable extra compiler fault in either comparison. The earlier untraced counts have no addresses. This diagnostic cannot tell which faults those particular children took, rule out intermittent costs, or overturn either half-fault veto.

[Issue](https://github.com/buster14a/buster/issues/7187#issuecomment-8302859827) · [Frozen trace plan](https://github.com/buster14a/buster-performance/blob/13928e0328327c7ce0527d0d6f49b65dc7b0700b/docs/measurements/startup-matched-7187-2027-01-02/PLAN.md) · [Raw streams](evidence/raw) · [All pairs](tables/pairs.tsv) · [Every child](tables/children.tsv) · [Fault events](tables/events.tsv) · [Replay](REPLAY.md) · [Review checks](REVIEW.md)

## Two separate comparisons

X is t7s. Y is the control at that pad. All differences are X minus Y. Each sum uses 28 child minor-fault counts. All four **traced** medians were 80. The historical medians were 80 vs 79.5 at each pad.

| `00162.c -O0` | Original Δ sum | Traced X / Y | Traced Δ sum | Compiler Δ | Launcher Δ | Gap Δ | Stack X / Y | Stack Δ | Unknown Δ |
|---|---:|---|---:|---:|---:|---:|---|---:|---:|
| 3168 vs t5s | +10 | 2,235 / 2,238 | **−3** | 0 | 0 | 0 | 23 / 26 | **−3** | 0 |
| 3696 vs t4s | +4 | 2,234 / 2,235 | **−1** | 0 | 0 | 0 | 22 / 23 | **−1** | 0 |

For 3168, t7s was lower, equal and higher in 10, 10 and 8 pairs. At 3696 the counts were 9, 12 and 7. The [pair ledger](tables/pairs.tsv) accounts for all 34 nonzero differences and 22 ties individually. The [order and copy splits](tables/summary.tsv) show why an aggregate is insufficient. At 3168 copy 0 contributed +4 and copy 3 contributed −5. At 3696 t7s-first pairs summed to −3 and control-first pairs to +2. This was one scheduled series. The signs do not establish an uninstrumented improvement.

## Where the faults landed

* **Compiler.** The 8,512 fixed events match the ordered [archived sites](../startup-00162-7187-2027-01-01/sites.tsv) for their own image and pad, comparing addresses and user IPs with kernel accesses marked separately. Every child has 13 instruction fetches, four ELF or read-only accesses and 59 BSS events on **71 distinct 4 KiB pages** in total. Repeated faults on the same BSS page count separately. One is a kernel write to BSS at `0xe00000`.
* **Launcher.** Each new launcher had exactly one child. Before exec its temporary stack faulted eight bytes below the top at libc `+0x12072a`. The entry fetch at libc `+0xe6e00` followed in 112/112 children. Neither adds a relative charge. The launcher's own rusage stays outside the child total.
* **Gap.** Across the 112 children, `wait4` counted 8,942 and perf sampled 8,830. Every child had a gap of one. This agrees with the [kernel argument-page diagnostic](../startup-position-7187-2027-01-01/trace/REPORT.md#why-perf-counts-one-fewer-than-wait4) at 332 string bytes. The event has no sampled address. Retain the gap as a separate term and apply no offset.
* **Stack.** Zero to two sampled faults per child landed in its mapped post-exec stack. The 94 events comprised 65 `_copy_to_user`, 17 `__put_user_8` and 12 [user-mode calls, pushes and stores](build/stack.tsv). At 3168 the user and kernel stack differences were +2 and −5. At 3696 they were +2 and −3. Three total ties have opposing user and kernel stack differences. No residual remains after the separate gap.

**A changed page need not add a fault.** At 3168 the `wf_is_macro_defined_src` fetch moved from `0x6b91d0` to `0x6b8c80` within one 64 KiB region. Event 44 is a [four-byte vpxor](build/crossing.txt) starting at `0x55fffd` in both images. Its last byte is at `0x560000`. The IP and fault address differ even though it is an instruction fetch. At 3696, t4s first fetched in the `0x580000` region at `wf_note_late_name_warm` (`0x5823c0`, event 68), t7s at `wf_type_element` (`0x58fff0`, event 56). Each paid once. Removing that corresponding event on each side aligns the other 75 by section, file region or BSS address, and function.

## Controls and scope

The [archived replay](tables/controls.tsv) detected the **t6s regression** at both high pads. In all eight archived launches per pad, event 41 fetched `wf_warp_inactive_if` at `0x6ced90` or `0x6cf120`. Text rose from 13 to 14, fixed events from 76 to 77. In the archived singleton block t6s rose by +37 against t5s at 3168 and +38 against t4s at 3696, or +27 and +34 against t7s. At pad 0 t6s and t7s both had 77 fixed faults. The archived optimized `00129.c` medians still satisfy the separate strict win, 138 vs 139 for both t4p and t5p at each of 1584 and 3696. The t6s and optimized checks used archived data only.

The [four image pins](pins/images.sha256), [launcher and input](pins/inputs.sha256), [transfer receipt](build/transfer.log), [schedule](pins/schedule.tsv) and [locks](evidence/locks) cover the run from 08:40:55 to 08:43:26 UTC on 2 January 2027. Seven four-round holds retained the [same 16 files](evidence/copies.tsv), seven visits per copy and 14 pairs per order per pad. The original slot projection ran 3168 then 3696 in each round. Each of the 112 children exited successfully and produced a fresh 1,504-byte object. No child or launcher incurred a major fault. No lost events were reported. No child was replaced.

The [offline decision](decision.md) and [sensitivity table](screen-sensitivity.tsv) were saved first at [6e5c0e920a](https://github.com/buster14a/buster-performance/commit/6e5c0e920a392c05f5ebb1f86ea7e8cdbce62e14). The trace authorization excluded the proposed untraced blocks. No new untraced measurement, qualification retry, gate change, timing, production edit or Step 2. The #6915 hold stands.

---
Agent session: 6b38b170-abd4-83eb-a8cc-98f0c5aad05c (Codex thread ID, no share URL exposed)<br>
Model: OpenAI / GPT-6
