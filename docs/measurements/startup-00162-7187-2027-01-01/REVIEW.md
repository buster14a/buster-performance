# Evidence review

**REVIEW CLEAR** for [131d1ecb6cf35509e5ddc92b670fa100b90a487c](https://github.com/buster14a/buster-performance/commit/131d1ecb6cf35509e5ddc92b670fa100b90a487c). Gemini 4 Neon at xhigh confirmed both follow-ups are resolved. No findings remain on the disposable evidence or its replay. **The relink remains rejected.**

Neon verified the published 139-file manifest with GNU Awk 5.4.2 and matched the independent hardware downloads, 24 build objects and recomputed copy, distribution and position tables. A fresh checkout on Debian reproduced the controller and image maps, passed the offline replay with mawk and again with Clang 23.1.4 AddressSanitizer and UndefinedBehaviorSanitizer. Requiring a pass rejected the record on both machines. [Size limits](https://github.com/buster14a/buster-performance/actions/runs/53194397281) and [CodeQL](https://github.com/buster14a/buster-performance/actions/runs/53194396830) passed. Only this review and the inventory change to record clearance.

## Review of the frozen plan and controller

**REVIEW CLEAR** for the [frozen controller and page diagnosis at 3ca7ad86977e1efb9acb1800b3aeda1444e6d8e0](https://github.com/buster14a/buster-performance/commit/3ca7ad86977e1efb9acb1800b3aeda1444e6d8e0). Gemini 4 Neon at xhigh raised two follow-ups for the report. The relink failed the uninstrumented comparison.

## Follow-ups

* **Test the after-trace claims explicitly.** [The C reader](trace.c) now compares t7s against t5s across all three direct placements, requiring the whole file-backed window sequence and BSS addresses to match. [The offline check](diagnostics.mk) requires the full t6s and t7s fixed address and IP tables for optimized `00129.c` to match at 1584, 3168 and 3696. All checks passed.
* **Explain the absolute offset and report both the removed fault and the vetoes.** [The report](README.md) separates the earlier multi-file lists from the single-input lists. [Position counts](checks/positions.tsv) show how often the first item rose in the earlier panel. This is observational evidence. No observation is corrected or discarded.

## Cross-checks

Neon rebuilt all 48 original images, traced the 18 at the requested placements and tested one order. The independent Debian build reproduced all 56 image hashes and both prior address tables. All 32 symbol changes matched Neon's audit byte for byte. The independent maps of the 1,378 fixed sites in the frozen traces agreed on every address, IP, section and offset. The 72 differences in function spelling involved memcpy and memmove sharing the same address and size. The published map uses the first containing symbol from GNU nm.

Neon checked the 28-round design, executed the single uninstrumented block and independently reconstructed the five decisions, copy medians and paired signs from a separate download. The decision table, hold log, block seal and stop file matched the second download. The [numeric sort](copies.mk) also agrees with the C reader. [The corruption tests](checks/negative.log) rejected 36 damaged inputs. No valid loss was rerun.

---
Agent session: 6b38047c-5b00-83eb-872c-813a08a06056 (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:852d003f-16b6-4a3b-bb5a-292450efab7e (T3 thread ID, private URL withheld)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
