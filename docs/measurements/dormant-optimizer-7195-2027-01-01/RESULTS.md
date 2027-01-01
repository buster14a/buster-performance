# What a dormant optimizer costs at plain `-O0`

**One executable passed the 1% plain `-O0` gate by keeping two compiled copies of the front end.** On the Ryzen 7 9700X, the slowest of 64 workload and placement combinations was **1.004965** on Lua at pad 528. With one process per file, ctest220 narrowly passed at **1.009766** after a required retest. Both 95% intervals cross the limit of 1.01.

This [#7195](https://github.com/buster14a/buster/issues/7195) follow-up measures a packaging option. It duplicates front-end and lowering code, leaving [#7187](https://github.com/buster14a/buster/issues/7187)'s single-front-end question open. **No `-O2` performance measurement was made.** The active optimizer tests compared outputs and diagnostics. All changes to the drivers were disposable. The expression loops were left untouched.

We used [frozen buster f52284f647](https://github.com/buster14a/buster/commit/f52284f6477a5f5e152c898d10e7bf29f80410f1). The [first four trials](https://github.com/buster14a/buster-performance/blob/a60932a6805ac481e87fe5fefd5bdc06e1846a5f/docs/measurements/one-engine-trials-7195-2026-12-31/RESULTS.md) supply the reference profiles and earlier sweep results. Throughout this report, A6 is plain `buster-cc` with a fresh layout, A5 adds only the optimizer fields, A4R compiles the plain driver and optimizer together in one translation unit, and A1 is unmodified `buster-opt`.

[Rebuild and verify](REPLAY.md) · [Executable hashes](build/embed.sha256) · [Raw files](https://github.com/buster14a/buster-performance/tree/2f10dc6b5225d0e21f1d547bcd91206c9f617a09/docs/measurements/dormant-optimizer-7195-2027-01-01) · [Raw SHA-256 digests](RAW.sha256)

## The smallest change tested that cleared the gates

Keep the plain compiler specialized for its static engine. Compile the existing optimizer separately. In the existing cold branch for a parsed `--wf-opt`, let the plain driver initialize libc if needed and pass the argument list and environment to one exported optimizer entry. Use Clang's `-funique-internal-linkage-names` on that unit and [one linker rule](build/ro.ld) to keep its constants out of the plain compiler's ordered data. [Driver patch](build/embedded.patch) · [rebuild command](build/rebuild) · [verification](REPLAY.md)

The optimizer unit exports only `wf_opt_driver_main`. The two sides share the start, memory and string routines. The rule selects `*optimizer.o` by filename. Preserve that name or change the selector and verify the resulting section. The active optimizer path now starts libc before entering the driver. This may change startup cost even for a clean optimized compile.

A6 is 3,414,184 bytes at pad zero. A4R is 4,709,624. The corrected file is 7,265,808, including a larger symbol string table. The mapped size and permissions are in [segments.txt](build/segments.txt). No conclusion follows about a smaller single-engine design, debugger support, the linker, or later steps.

## Where the 2.94 million instructions went

I first matched the three binaries to their [recorded digests](controls/bins-sha256sums.txt), disassembled them and counted executions of their original instruction addresses. The table uses the replay with the archived path spellings, the 9700X's headers and directory names. It recovered **2,936,911** of the original **2,936,945** instructions and **233,648** of **233,661** branches. The 34-instruction residual is unassigned. That replay also found 922,067 of 922,092 extra shell instructions. The traces were made off-host. All qualifying times and hardware counters came from the 9700X.

| SQLite function or group | A4R minus A6, instructions | What executed |
|---|---:|---|
| `wf_eval_expr` dispatch only | +484,924 | 44,084 calls × 11 instructions on the null path |
| Existing direct evaluator behind it | +381,358 | Extra engine argument, reloads and a second guarded access |
| `wf_calls_check_warm` | +292,767 | 2,005 entries instead of 215 |
| Direct statement body | +222,596 | More stack traffic around the same work |
| `wf_lower_tile` | +131,053 | Changed declaration and helper paths |
| `wf_eval_direct_call_hot` | +118,288 | More instructions in the direct call path |
| `wf_lower_function` | +97,563 | Includes the per-function check and its calling code |
| All other functions, net | +1,208,362 | Includes savings such as −45,952 in `wf_call_plain_values_warm` |
| **Total** | **+2,936,911** | **+3,135,411 added and −198,500 saved** |

[All functions and counts](trace/sqlite3.tsv) · [disassembly with dynamic hits](trace/sqlite3.samples) · [shell](trace/shell.tsv). Counts are exclusive. The two renamed base walks are paired with the plain implementations, and the wrapper has its own row. Stack operands below overlap these totals.

- **Loss of static specialization.** A5 and A6 address the fixed engine directly. At `0x4c88ce` A6 reads the field relative to RIP. In A4R the optimizer also reaches shared helpers through context pointers. The evaluator takes the engine in RDI, saves it in RBX at `0x4f93d9`, then stores it to the stack at `0x4f93fb`. The direct evaluator executes 985,452 instructions with explicit RSP-relative operands versus 727,397. The statement body goes from 159,480 to 340,025. The extra argument also pushes a seventh argument onto the stack at `0x4f98b6` on 36,061 calls. The callee reads it at `0x4fa2cb`. These counts show register pressure and changed code generation. The measurements do not separate the contributions of individual LLVM passes.
- **The dispatch runs even when the optimizer is idle.** [The wrapper](https://github.com/buster14a/buster/blob/f52284f647/src/buster/compiler/lower.c#L21809) loads `eng->opt` at offset `0x13728`, tests and branches, calls the base implementation, reconstructs the return value, and returns. Its 11 instructions at `0x4f9e50–0x4f9e75` include three control transfers. Another 29,339 reads occur at `0x4f9aef`. No IR walk executed. No expression code was changed.
- **There is a real batching regression.** The [optimizer-only call](https://github.com/buster14a/buster/blob/f52284f647/src/buster/compiler/lower.c#L34034) forces pending call checks after every function. On A4R, `0x4f5564` tests the count, `0x4f57f2` calls the checker 1,995 times, and another 10 calls come from settling the log. A6 uses the [64-call threshold and queue-end flush](https://github.com/buster14a/buster/blob/f52284f647/src/buster/compiler/lower.c#L38640). Eight-lane iterations rise from 1,646 to 2,831. [Guarding only that flush](controls/batch.patch) restored 215 entries and saved about 353,192 instructions across the program. It still left **2,583,753** extra on the 9700X. This was a pad-zero diagnostic.
- **Fields alone are cheap.** The original A5 median was 1,175 instructions below A6. The trace attributes −1,177 to `wf_jump_name_cold` and +2 to `wf_cc_compile`. The 36-byte jump entry uses a multiply where the 32-byte entry uses move and shift sequences. Relative to A5 the original A4R excess was 2,938,120.

## How much of the cost comes from layout?

For every pad I built the plain compiler once with the archived A6 profile, checked the full binary hash and relinked **the very same pad and compiler objects** with an independently compiled copy of frozen A1. I renamed only the optimizer's defined symbols for this control. The original archived A6 objects also reproduced the linked control at pad zero. In this control the optimizer was retained but unreachable from the plain driver. All seven measured plain functions had identical page offsets on each side at every pad.

| Comparison against A6 | SQLite instructions | Shell instructions | Extra median faults, SQLite / shell | Worst main sweep |
|---|---:|---:|---:|---:|
| A4R, shared code | +2,936,944 | +922,090 | +4 / +3 | 1.025575, prior sweep |
| A5, fields | −1,175 | −196 | 0 / 0 | 1.0022, prior two workloads |
| Batch, guard only | +2,583,752.5 | +856,353 | +4 / +3 | Counts only |
| Link, unchanged objects | +1,017 | +1,051 | +1 / +1 | 1.005889 |
| Live, first cold dispatch | +1,017 | +1,051 | +1 / +1 | 1.007122 |
| RO, Live with private constants | 0 | +0.5 | 0 / 0 | Counts only |
| **Embed, shared startup and private constants** | **0** | **0** | **0 / 0** | **1.004965** |

These are differences of medians from the [final rotation](counters/final-agg/sqlite3-G1.txt) and [shell](counters/final-agg/shell-G1.txt), with RO from its own [paired test](counters/ro-agg/sqlite3-G1.txt). The [initial rotation](counters/agg/sqlite3-G1.txt) reproduced the original gap of 2,936,945 SQLite instructions. The final rotation differed by one instruction. The trace is a separate measurement. Each count is conditional on pad zero. The timing gate uses complete process wall time.

The first extra link moved the literal `/usr/include` from `0x4387b1` to `0x4397fc`, byte 49 to 60 in its 64-byte block. Its terminator crossed a boundary. [The compiler's strlen](https://github.com/buster14a/buster/blob/f52284f647/src/buster/app/cc_start.c#L460) ran seven extra instructions and two branches on 145 SQLite calls and 150 shell calls. That accounts for **all** of the linked control's traced excess, 1,015 and 1,050. RO put the literal back, removed the additional median fault and matched A6's per-function instruction counts, as did Embed. The RO comparison isolates constant placement. It does not identify which single data page caused the fault.

The final SQLite medians were 104,774,662 user instructions, 12,457,795 branches and 243 faults for both A6 and Embed. A4R retired more branches while incurring fewer mispredictions in the initial rotation. Idle optimizer code alone cannot explain its slowdown. Subtracting the worst ratios of two different builds would not be a valid estimate of the cost of each instruction.

## Gates and output

The [corrected sweep](sweeps/embed-report/report-final.txt) ran on CPU 2 with its sibling offline, through the shared queue. Holds were 90.81, 98.53 and 21.16 seconds. The 64 cells satisfied the stock early-stop rule. Even the largest upper bound for completing all 25 rounds was 1.007304. This bounds completion on those copies only. Five of seven functions shifted by −64 bytes on pads 1056 and 3168 in Embed. All seven still occupied eight distinct page offsets and four line positions. Link is the comparison with equal offsets.

| Workload | Mean | Worst | Pad |
|---|---:|---:|---:|
| SQLite | 1.000590 | 1.003836 | 3168 |
| Shell | 0.998839 | 1.001952 | 1584 |
| Lua | 1.000650 | 1.004965 | 528 |
| musl | 0.996488 | 0.999817 | 1584 |
| ctest220, batched | 1.000010 | 1.002518 | 1584 |
| raddbg | 1.000070 | 1.001673 | 528 |
| radbin | 0.999841 | 1.001980 | 2640 |
| lnk | 0.999580 | 1.003098 | 528 |

The plain-driver matrix matched all 424 inputs with warnings, then all 424 with `-w`. Each mode accepted 401 with identical object bytes and refused the same 23 with identical status and diagnostics. All 19 comparator controls and the independent Stage 0 cross-check passed. On the 9700X the eight workload manifests matched on every pad, covering 1,594 translation units per pad, with matching status, stdout and stderr. [Checks](checks/matrix/ref-embed.log) · [one full output manifest](checks/validation/embed.embed.p0).

The explicit optimizer path matched standalone A1 on 848 comparisons each at [`-O0`](checks/matrix/ref-opt0.log) and [`-O2`](checks/matrix/ref-opt2.log). The earlier 43 differences between real A1 and A6 remain. Keeping the two routes separate preserved forced capture and SPMD semantics. The [route tests](checks/embed-routes.log) cover `--host-tier=zen5`, SPMD, refusals, a flag consumed as an output operand, a mode probe, SQLite and shell. Each traced mode probe had only the initial exec.

### One process per file

The main sweep compiles the 220 C tests in a batch. To measure startup separately we launched one compiler process per source, using the original trial’s default plain mode. The table reports the deciding between-files wall estimate.

| Workload | Slowest deciding ratio | Pad | Mean extra faults per file |
|---|---:|---:|---:|
| `int x;` | 1.009410 | 2112 | 0.0000 |
| ctest220, 220 fresh processes | 1.009766 | 1056 | −0.0014 |

Both passed the prespecified wall-time rule after mandatory four-set retests. At pad 528 the tiny source went from 1.010242 to 1.001097. At pad 1056 ctest220 went from 1.010290 to 1.009766. At that closest point the between-files 95% interval was **1.00807–1.01147** and the between-rounds interval was **1.00829–1.01099**. Both cross 1.01. This is a narrow measured pass, with limited precision for fresh placements.

Live had added 0.4555 faults per ctest file. With private constants the final per-pad differences range from −0.00625 to +0.00170 per file, including three slightly positive observations. The identical-binary control averaged −0.00163. There is no measurable systematic increase here. The data cannot show that every individual file or pad avoided extra faults. The [preflight](small/small-final/preflight.txt) and [postflight](small/small-final/postflight.txt) each verified 7,072 exact ELF objects, four builds × eight pads × 221 inputs. [Full per-attempt ledger](small/small-final/runs/locks-ledger.tsv) · [all unrounded comparisons](review.txt).

## Review and scope

Gemini 4 Neon at xhigh independently checked the disassembly and reviewed both handoffs. The first handoff is labeled Live in the tables. The first prototype passed the normal custom-start tests but dereferenced a null entry stack when linked with the ordinary CRT. I reproduced exit 139 in that alternate build, replaced the handoff with the single shared startup, and [rechecked both entry points](build/crt-test.log) including the host-tier override. Neon accepted the revised disposable design. The conventional entry test used the release objects with the special entry flag removed. Sanitizers and optimized-mode timing remain outside these results.
