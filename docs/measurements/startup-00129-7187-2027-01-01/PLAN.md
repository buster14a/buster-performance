# One relink for the two extra faults in 00129.c

For [#7187](https://github.com/buster14a/buster/issues/7187#issuecomment-8287665929), use the [directive-helper record](../directive-helpers-7187-2027-01-01) at `3134a7b648353af48117116753b534169f229169` and Buster `f52284f6477a5f5e152c898d10e7bf29f80410f1`. Freeze this plan after attribution and before running the new image. Only the four previously selected cases are in scope. No production work, shared walks or changes to #6915.

## What to change

At both pads the [first touches](trace) include 23 executable faults for t5s and 20 for t5p. The three t5s first touches in 64 KiB windows starting at `0x6a0000`, `0x6b0000` and `0x6c0000` occur during optimizer predefinition. Separate [entry probes](entries) show eleven functions entered there, including calls after lexing begins. Packing just the first three could leave another entry to fault on each displaced window.

Use [one order change](build/order.patch). Remove those eleven symbols from the shared order and insert them in their original relative order immediately before `wf_register_define_lazy`. This puts them in the window at `0x6d0000` already reached by `wf_opt_driver_main`. Predict three fewer executable faults on 00129.c than t5s and no change to the read-only faults. Check this with the [diagnostic recipe](trace.mk) before the decision. There is no second candidate, tuning by pad or opportunity to revise the order after measuring.

Relink [these eight images](build/layout.sha256) from t5s objects with exactly the original pad, profiles, flags, scripts, linker and runtime. Reproduce the [32 control hashes](build/frozen.sha256) [including both Trial 5 arms](build/trial.sha256). Check the placements at all eight pads. Keep the 15 shared helpers, the single compiled lexer, the fixed direct storage and independent walks.

## What decides

Gemini 4 Neon at [xhigh](checks/neon.json) will reproduce the relink, check the hashes and run the measurements on the Ryzen 7 9700X. Each run gets its own host lock. Use CPU 2 alone with its sibling offline, ordinary ASLR, 4 KiB pages, four independent copies per arm in tmpfs, the original launcher and the original arguments and clean environment. A 53-byte stage path keeps 12 pointers and 341 bytes of strings. Keep the controller and raw receipts. Diagnostic runs never enter the screen.

Run **one uninstrumented block** with `--wf-opt -O2` on [the four pairs](prior.tsv). Use 00129.c and 00176.c at 1584, 00168.c at 3168 and 00129.c at 3696. The four balanced positions are t4p, t4s, t5p and t6s in the original orders 0132, 1203, 2310, 3021. Append frozen t5s to **each** row. This fifth reference has a fixed position, preserving the original four-way balance and every within-row neighbour pair. Do not infer timing from this design.

Repeat seven cycles of four rows. Use copy `(cycle + rotation) % 4` for every program in a row. Each file and pad gets 28 fresh children per program, seven per copy, 560 children in all. Require successful exit, fresh nonempty output, zero major faults, distinct copies, matching hashes and exact launcher totals. An invalid log is an error.

Subtract the **program medians** of child `wait4` minor faults separately in each row, using sorted positions 14 and 15 and integer arithmetic. Both t5p (matched private) and t4p (frozen private) retain their veto. Report t6s relative to both shared builds too and stop on **any** positive candidate delta, even half a fault. No averaging, pairing-based override, filtering, retries or subsequent workloads. A clean block would establish only these four results. Publish the evidence either way and have Neon check it independently.

---
Agent session: 6b37ec77-f700-83eb-8f9a-ca218e392072 (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:b24093d5-1f1e-4310-baa7-e514ef032897 (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
