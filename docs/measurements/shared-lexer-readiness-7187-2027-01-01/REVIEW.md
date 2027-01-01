# Review of the disposable builds

**The early K and W layouts are superseded.** Gemini 4 Neon at xhigh led the performance investigation and reviewed the link rules. Codex owns the independent comparison, disposition of each finding, hardware verdict and publication. The selected candidate is Trial 4 at pad-zero SHA-256 `bc933f95d19a227081b6022b6e48ab276334435b28360221f685b482ae11a23d`. Its private control is `3104532d586b9d008d6d2e680918eb6dfff78160c571c6ae036700eed1dcacad`. Neon cleared this design for measurement. The speed decision requires the measured results.

### What changed after review

* **Unstable ties.** The early symbol lists ranked unprofiled include helpers equally. In the first W pair the order of `wf_vfs_ht_grow_cold`, `wf_pp_cur_dir_grow_cold` and `wf_vfs_find_guard_cold` differed between the [two lists](build/early). The generator now breaks rank ties by symbol name. The [release lists](build/release) share the same 2,574-line direct prefix with SHA-256 `8e3fea53b659462d9d244d9b9e0bba25918f1071054565174986ecd23fd6c336`. The Makefile compares the actual prefixes. W with its original ordering stays diagnostic. The [second link with fixed ties](build/stable.log) retains the W data placement so those two changes can be distinguished.
* **Unrelated data in the direct region.** The optimizer wildcard in [K](build/alternatives/k.ld) and [W](build/alternatives/ws.ld) included backend tables such as `wf_op_lut32`. The shared optimizer did not define a lexer but still contributed constants to `.cc_ro`. In Trial 4, explicit relocation-based section lists replace that wildcard. The two `.cc_ro` sections now take only direct-object inputs. The earlier order's overlap between the table sets has been removed.
* **Where to put the second copy.** Group named tables reached by compiled lexer entry points in `.lexer_ro`. The [shared link](build/release/cand.ld) has no optimizer contributions there. The [control](build/release/pair.ld) includes the private scanner's named constants. In each optimizer's `.dormant_ro`, the constants referenced from startup and the first 75 trained names precede the other constants and strings. Tables already assigned to the lexer are omitted. No code-page alignment between the two translation units absorbs the offset pad.
* **What a fair comparison establishes.** Both arms use the same rule for grouping active scanners and identical direct compiler objects. With the private scanner's tables present, some direct-mode data move to a later 64 KiB region. An isolated layout can leave the private scanner's data with the rest of the optimizer instead. The [third diagnostic series](tables/screen.tsv) includes this sensitivity case as `x`. We make no claim that removing a scanner intrinsically accelerates direct compilation or dominates every possible private-scanner layout. The [frozen controls](REPRODUCTION.md) keep the earlier packages independently visible.
* **Strict decisions.** Tiny positive deltas are reported as misses. A tie in an exploratory, fixed-address child census is insufficient. The regular timed comparisons retain ASLR and use both orders. Their recorded time rule alone triggers retests. No replay or re-link is a retry of the same programs for a more favorable result.

### Ownership and safety

The C change is exactly the [previously reviewed patch](../shared-lexer-7187-2027-01-01/review/REVIEW.md). Its inline helpers, hidden imports, direct late-libc call, separate jump-name column, installed-header path and standalone guards are retained. The [IR check](checks/static/ir-owners.txt) attributes 194 pre-optimization definitions from `lex.c` to the direct object and none to the optimizer. Both see 16 inline helpers. The [type report](checks/static/abi-final.txt) preserves all original plain offsets and checks 12 common records. A [relocation check for K](checks/static/ks/specialization.txt) found 1,428 functions referring to fixed storage and no overlap with the 504-function direct-call closure of the shared API. That closure excludes indirect transfers and the libc restart.

The source patches, linker scripts, block profiles and order files are experimental evidence. No changes were made to the compiler repository. The scripts use frozen symbol names and Linux/x86-64 ELF conventions. The effect of 64 KiB grouping is specific to the tested kernel, binary and workloads.

---
Agent session: 6b37965b-b60c-83eb-a08a-69fae63b607b (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6

Agent session: [private session](https://app.t3.codes/threads/b3daff85-79c6-4426-92d5-e5f035648cec/mcp%3Ae3d43258-001e-41db-8e2f-f64397e78ad6)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
