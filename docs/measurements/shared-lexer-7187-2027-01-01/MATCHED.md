# What changes under the same placement method

**The original driver is the requested speed reference.** We also asked how much removing the private scanner costs when a combined executable already has lazy startup, compact entry code and profile-guided placement in both objects. We built this extra control after review. We kept the original decisions and tested the very same `packed` binaries again against a different program.

## Comparison

[`paired`](build/paired) starts with the final program. For the optimizer compilation it restores the private `lex.c` include and its internal linkage. The optimizer has its own full block profile and order from the same 216-run training method. The build reuses the [exact eight direct objects](build/paired-objects.sha256), [startup grouping](build/pack-order), engine layout, jump-name storage, late libc start and linker scripts. Both sides of the optimized corpus sweep receive `--wf-opt -O2` at the end. In the startup measurements both receive the same two leading flags. Argument parsing work is common to both.

- [GDB](checks/paired-entry.tsv) stopped at different lexer addresses on the two routes at all eight pads in `paired`. It stopped at the [same addresses](checks/packed-entry.tsv) in `packed`. [The control's optimized hot list](checks/paired-O2.places) tracks its private scanner.
- The [optimizer import and call audit](checks/pair-proof.log) shows that the control imports just three `wf_*` startup symbols from the direct object, versus the shared program's additional 56 interface names. All 723 control and 695 shared optimizer profile names resolve.
- In `packed`, optimized calls execute the 5,019-byte core at `0x544080` at pad zero. It was built with the direct compiler's flags including IPRA and four additional tuning settings. The training driver used its plain default mode. That core lies 1,160,032 bytes before the optimized entry.
- In `paired`, the private 5,708-byte core at `0x67c3c0` uses the optimizer's own flags and `-O2` training. It lies 53,216 bytes after the optimized entry. The optimizer has ordered sections in both cases.
- Sharing cuts [166,080 bytes of `.text` and 30,168 bytes of `.dormant_ro`](checks/sizes.tsv). The start of `.text` changes from `0x550000` to `0x540000`. The comparison measures these placement, code generation and call-boundary effects together. Neither the frozen standalone optimizer nor the original #7195 Embed was rebuilt with an optimizer profile.

The [training set](https://github.com/buster14a/buster/blob/f52284f647/src/buster/tools/dev/layout.c#L113-L124) includes ctest220, musl, Lua, shell and SQLite. The RAD programs were held out. All output and active-placement checks passed before the new runs, including the [matrix](checks/matrix/paired-results), [route probes](checks/paired-routes.tsv) and 25,504 native comparisons.

## Wall time against the private scanner

Each ratio is `packed / paired`. The means below are equally weighted over cells in the indicated subset. The largest unrounded ratio still decides the 1.01 test. See the [plain](sweeps/match0/report-final.txt) and [optimized](sweeps/match2/report-final.txt) sweep reports.

| Mode | Workloads | Cells | Mean | Worst | Workload and pad | Over 1.01 |
|---|---|---:|---:|---:|---|---:|
| `-O0` | In training | 40 | 0.999769 | 1.006537 | musl 1584 | 0 |
| `-O0` | Held out | 24 | 1.000968 | 1.005117 | radbin 2640 | 0 |
| `-O0` | All | 64 | 1.000219 | 1.006537 | musl 1584 | 0 |
| `-O2` | In training | 40 | 1.000416 | 1.007267 | Lua 1584 | 0 |
| `-O2` | Held out | 24 | 1.003207 | 1.006227 | radbin 3696 | 0 |
| `-O2` | All | 64 | 1.001462 | 1.007267 | Lua 1584 | 0 |

This changes the interpretation of the apparent speed gain on the optimized route. The mean is 0.985915 vs the original optimizer and **1.001462** vs the similarly trained private scanner. The worst optimized result against `paired` is 1.007267 on Lua. The benefit in the first comparison cannot be attributed to removing the second lexer.

## Tiny jobs expose a tradeoff

| Mode | Workload | Worst | Pad | Time misses | Mean Δ faults/file | Pads with more faults |
|---|---|---:|---:|---:|---:|---:|
| `-O0` | `int x;` | 1.001722 | 3696 | 0/8 | +0.0000 | 0/8 |
| `-O0` | ctest220 | 1.003232 | 2640 | 0/8 | −0.0011 | 2/8 |
| `-O2` | `int x;` | 1.015852 | 528 | 5/8 | +1.0312 | 8/8 |
| `-O2` | ctest220 | 1.011310 | 1584 | 3/8 | +0.9458 | 8/8 |

At `-O2`, **five of eight** `int x;` placements and **three of eight** ctest220 placements still miss after the required [retests](tables/tiny-cells.tsv). The worst `int x;` cell, at 528, went from 1.020140 to 1.015852, with 95% intervals of 1.010530–1.021202 across files and 1.013153–1.018610 across rounds. On ctest220 at 1584 it went from 1.011005 to 1.011310, with corresponding intervals of 1.009810–1.012813 and 1.010952–1.012115. All 16 optimized cells show more faults than `paired`.

At `-O0` all time estimates pass. The plain `int x;` fault differences are zero. The unbatched ctest220 mean is −0.0011 faults per file. Two pads have positive differences, +0.0017 at 528 and +0.0085 at 1056. They exceed a strict per-pad zero limit, even though the average is slightly negative.

The [individual child check](tables/match-file-faults.tsv) reads `wait4` separately. At optimized pad zero, mean child medians were 149.56 faults with `paired` and 150.49 with `packed`. Of 220 inputs, 130 had a higher median for `packed`. The 63 with a literal `#include` averaged +2.36 and the others +0.35. The corresponding plain means were 50.36 and 50.37. These are exploratory counts with four copies and 16 readings per file per arm. The [timed launcher](tables/tiny-cells.tsv) counts the whole workload, including its own overhead.

### First extra touches on `int x;`

The [four-arm `match2` rotation](tables/counts.tsv) covers opt, Embed, paired and packed. At pad zero the private and shared versions used 63 and 64 median page faults on this job. Median user instructions were 20,780 and 21,048. The separate [fault samples](tables/fault-attribution.tsv) show two extra read-only touches, offset in part by one fewer executable fault. The sampled total can differ from a repeated median.

The [first access](faults/packed-2.txt) after entering the shared tile path, sample 49 at `0x54ac92`, loads the `df df df df` mask from `0x423394` for the [hexadecimal look-ahead](https://github.com/buster14a/buster/blob/f52284f647/src/buster/compiler/lex.c#L8892-L8899). Sample 50 at `0x5441c9` reads [the low-byte classification table](https://github.com/buster14a/buster/blob/f52284f647/src/buster/compiler/lex.c#L8427-L8430) at `0x410880`. Neither appears as a fault in [the private path](faults/paired-2.txt). The [load instructions](checks/fault-origin.txt) address those same two regions at every placement. These are faults inside the shared scanner. The original Embed's earlier libc loss is a different cost.

### Change just the table positions

A first [unmeasured attempt](build/near-rejected) was [rejected](build/near-rejected.log) because a second local name in the optimizer moved other tables. For the [corrected test](build/seat) we gave that private name a distinct spelling at compile time. Its original-order control matches every loaded byte of `packed`. We then exchanged the direct object's two 128-byte tables, `wf_ascii_lut_lo` and `wf_pp_dup_tok`. The first now sits at `0x4203c0` in the same 64 KiB region as the look-ahead mask. [All other symbol locations](build/seat.log) stay fixed. [The byte check](tools/table-proof.py) accounts for every changed byte in the load segments, down to [six address operands](checks/seat-instructions.tsv). No walk or instruction sequence changed.

At pad zero the [mask fault remains](faults/seat-2.txt), while the following ASCII-table fault disappears. In the [`seat2` rotation](tables/counts.tsv) the median goes from 64 to 63 faults, and from 321,834 to 317,032 whole cycles, with one fewer user instruction. Plain `-O0` stays at 40 faults. The [fresh-output experiment](tables/table-swap.tsv) uses eight new four-file sets in both orders.

| `int x;`, shifted table over reference | Between files, 95% | Between rounds, 95% | Δ faults |
|---|---:|---:|---:|
| `-O2` / unchanged shared scanner | 0.986294 [0.982264, 0.990341] | 0.986065 [0.983604, 0.988532] | −0.96875 |
| `-O2` / placed private scanner | 0.999176 [0.996156, 1.002206] | 1.000443 [0.985238, 1.015883] | +0.06250 |
| `-O0` / unchanged shared scanner | 1.000191 [0.994643, 1.005770] | 1.001668 [0.997550, 1.005803] | 0.00000 |

This identifies the low-byte table's cold mapping as a material source of the optimized one-file loss. Against the private scanner, the shifted version's between-rounds interval still crosses 1.01 and its measured fault difference is slightly positive.

### Seven further code placements

Pad 0 was the discovery case. The [replication](build/extend-seat) keeps the table order selected there. The other seven pads change code placement. **Data placement stays fixed.** The mask, shifted table and private table have the same addresses at every pad. The result tests sensitivity to instruction placement, with no randomized variation in the read-only regions or data-cache sets. The [mapped-image proof](checks/position-proof.tsv) accounts for all 248 changed bytes at every pad. The [breakpoint addresses](checks/shifted-entry.tsv) match those of the original shared version at each pad. The shifted program matched all 25,504 native outputs.

We used the same two-order startup harness for both jobs at every pad, with two sets first and four on any required retest. `table2` compares the shifted shared build with the separately trained private scanner, so all of the optimized comparison's flag and profile qualifications still apply. `table0` compares the shifted shared build with the unmodified shared build to test for a new plain-startup cost. The table shows wall time, core-cycle ratio and the change in faults per file at the worst wall placement. [All deciding estimates, both 95% intervals for time and cycles, and per-pad faults](tables/tiny-cells.tsv) are available.

| Route and job | Pad | Between files, 95% | Between rounds, 95% | Cycles, files | Δ faults/file | Time misses | Pads with more faults |
|---|---:|---|---|---:|---:|---:|---:|
| `-O0` `int x;` | 3168 | 1.003849 [0.896122, 1.124526] | 0.998223 [0.987874, 1.008680] | 1.004034 | +0.0000 | 0/8 | 0/8 |
| `-O0` ctest220 | 3696 | 1.000752 [0.972287, 1.030051] | 1.000949 [0.998378, 1.003528] | 1.000772 | +0.0011 | 0/8 | 3/8 |
| `-O2` `int x;` | 528 | 1.001691 [0.989479, 1.014053] | 1.002760 [0.996730, 1.008827] | 1.001526 | +0.1250 | 0/8 | 3/8 |
| `-O2` ctest220 | 1056 | 1.010204 [1.008943, 1.011466] | 1.010594 [1.010040, 1.011149] | 1.010239 | +0.5310 | 1/8 | 8/8 |

On optimized `int x;`, **all eight wall estimates are now within 1.01**. The worst is 1.001691 at pad 528, down from 1.015852 at that same pad before the exchange. The mean fault difference against `paired` goes from +1.03125 to +0.015625. Three pads are still slightly positive. The 95% interval across files at 528 extends to 1.014053.

On optimized unbatched ctest220 **one wall estimate still misses**. At 1056 the initial 1.010534 becomes 1.010204 on the required retest. The interval across files straddles the boundary. The interval across rounds lies above it. The mean extra faults per file drop from 0.946 to 0.438, with increases at all eight pads. These are separate comparisons against the same private scanner. They do not measure a paired difference between the two shared layouts on ctest220.

On the plain route all 16 wall estimates are within 1.01 against the original shared version. The `int x;` fault differences are zero or lower. Three unbatched ctest220 pads have small positive differences, with a maximum of +0.00625 faults per file, despite an average close to zero. This also fails a strict per-pad zero test. The complete candidate for the original comparisons remains `packed`.

Moving the low-byte table tests the **second** extra read-only fault. It leaves the mask access and the rest of the constant pool in place. Macro handling may use the displaced `wf_pp_dup_tok` and other tables in the old region. The scanner uses this table throughout long inputs. This startup experiment does not bound its cost on large translation units. No shifted binary replaces a main-sweep result.

### Why the table position matters

The mask at `0x423394` and the shifted table at `0x4203c0` occupy different 4 KiB pages. Their page bases are 12 KiB apart. Both lie within `0x420000–0x42ffff`. The original slot, `0x410880`, is in the preceding 64 KiB region. Moving the table also changes its data-cache index. It does not remove a page translation.

The kernel's `fault_around_bytes` setting was [unavailable to the unprivileged user](holds/mapping.log). We measured the behavior directly. The [mapping probe](tools/mapping.c) reads the mask and one other byte from a fresh file-backed mapping with the same alignment and file offset. It rotates 48 candidate pages over 16 rounds in each of the two cached program files. Every mask read took one minor fault. [All 512 second reads](tables/mapping.tsv) in the same 64 KiB region took zero extra faults. Of those, 32 touched the mask’s own 4 KiB page and 480 touched the other 15 pages, including the shifted slot. All 1,024 outside the region took one. There were no major faults. This establishes the observed window on this kernel and these files. A narrower mapping window could separate the two loads again.

The table was exported as `BUSTER_WF_LEX_API` in the [trial](build/lexer.patch), retaining its original placement in `.rodata`. The 11 tables marked `BUSTER_WF_LEX_LUT` go into `.lexer_ro`. Other exported tables such as `wf_ident_char_lut`, `wf_nl_tail_lut`, `wf_char_esc_lut` and `wf_hex_lut` still sit in the earlier region. The controlled exchange leaves them where they were.

### Batches

In [the matched batched ctest220 rotation](tables/batched.tsv) sharing reduced median user instructions by about 4,404 at both pads. Faults rose from 945 to 955.5 at zero and from 946 to 955 at 2112. Median whole cycles went from 24.755 M to 24.854 M and from 24.733 M to 24.909 M, respectively. The [independent instruction trace](tables/trace-functions.tsv) also shows little net change, −4,333 hits. On [00220](tables/fault-attribution.tsv), the shared version incurred five more executable-region faults than the private one. Both incurred eleven read-only faults. The two early loads on `int x;` do not explain all of the larger jobs. Across all optimized sweep cells the extra [faults per batch](tables/resources.tsv) range from 8.5 to 13.25 against the placement-matched arm.

---
Agent session: 6b375f34-4c50-83eb-9ebc-90b2ee08507c (Codex thread ID, no share URL exposed)
Model: OpenAI / GPT-6

Agent session: mcp:ce42779f-dab7-44af-b6dc-c973751ba082 (T3 thread ID, no share URL exposed)
Model: Google Antigravity / gemini-4-neon (thought_level=xhigh)
