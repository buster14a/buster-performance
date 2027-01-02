# Matched singleton trace for [buster #7187](https://github.com/buster14a/buster/issues/7187#issuecomment-8302859827)

Only the trace part of the [offline design](decision.md) is in scope. Keep the saved [sensitivity estimates](screen-sensitivity.tsv) separate. No untraced study, qualification, retry, timing, layout change or Step 2. t7s remains stopped. The #6915 hold stands.

## Frozen comparison

One fresh `00162.c -O0` child per launcher. Run the [112 launches](pins/schedule.tsv) once. The historical count column is for identification only. Keep the original order of the surviving slots within each round. The two pairs have different orders in some rounds.

| Pad | Candidate (slot 5) | Control | Historical median difference | Historical sum difference |
|---|---|---|---:|---:|
| 3168 | t7s | t5s (3) | +0.5 | +10 |
| 3696 | t7s | t4s (1) | +0.5 | +4 |

[Projection](schedule.awk) reads both [original logs](../startup-00162-7187-2027-01-01/raw) and checks the seven-slot permutation. In round `4c+r`, use copy `(c+r) mod 4`. At each pad each arm visits each of four copies seven times, with each relative order represented 14 times. Keep all 16 inodes across the seven four-round holds. Each hold is a complete cycle in this single trace series. Each round visits 3168 then 3696.

Require [four exact hashes](pins/images.sha256) before the first launch, plus [launcher and input](pins/inputs.sha256), [runtime](pins/runtime.sha256), script and schedule hashes. Reproduce only these four images from the frozen build inputs. Keep the 53-byte stage, 108-byte source path, seven arguments, 12 pointers, 332 string bytes, output handling, CPU 2 alone, 4 KiB pages and ASLR 2. Take the 9700X lock separately for each cycle. Record copy identities and check files before and after each hold.

## Evidence and interpretation

1. Save each wait4 receipt and inherited period-one perf stream with task events, maps, sampled address, IP, symbols and loss counts. Omit kernel module mappings and zero numerical kernel IPs. Preserve failures without replacement. Check successful child status, fresh nonempty output, major faults, lost events and all arithmetic before interpreting a pair.
2. Resolve child events around the actual exec boundary. Match old-address-space events against the temporary spawn stack and glibc offsets. Keep the unsampled wait4 excess separate. The [argument-page study](../startup-position-7187-2027-01-01/trace/REPORT.md) predicts one at this footprint. Report any unexplained difference as unknown.
3. Match post-exec addresses to the compiler image and stack using the maps, inode, ELF and [prior sites](../startup-00162-7187-2027-01-01/sites.tsv). Compare the ordered per-image sequences with multiplicity. Distinguish a changed first reader from a net extra event. Report a divergent launch individually. Never replace its sequence by the mode. Reconcile each pair as t7s minus control and retain copy and order splits.
4. Check the same logic on the archived t6s skip fetch at both pads and the pad-0 control, without executing t6s. A repeatable new compiler event and an intermittent event both matter. Equal image counts with a complete accounting elsewhere explain only the new traces. The old untraced launches cannot be individually attributed and this study cannot establish an uninstrumented effect.

The acquisition adapts the [earlier paired trace](../startup-disputes-7187-2027-01-02/trace/scripts) at `41a4c0f669`. Original material uses Apache-2.0 WITH LLVM-exception. External material retains its existing terms.

---
Agent session: 6b38b170-abd4-83eb-a8cc-98f0c5aad05c (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6
