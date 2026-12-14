# Tier 1 dispatch alignment (#3909)

This experiment measures the cost of crossing a 64-byte instruction-cache line in the Tier 1 dispatch paths identified by [#3909](https://github.com/buster14a/buster/issues/3909) and the [#3894 measurements](https://github.com/buster14a/buster-performance/tree/d440e129f944f5c672efe009886586d3a648cf86/docs/measurements/tier1-icache-layout-3894-2026-12-01).

## Result

Ship entry placement for a single wide loop dispatch. It reduced speedtest1 cycles by **0.445%** across the 32 paddings and produces the same linked machine code at each padding as the compiler implementation. The in-function approach saved another 0.129 percentage points in this campaign. Entry placement preserves the instruction layout within the symbol, with no in-function padding or branch resizing.

Keep ordinary placement for Lua's threaded dispatches. Putting all 78 spans in one line increased the sum of the five scripts' cycles by **0.353%** across 33 link orders and grew `luaV_execute` by 544 bytes. The calls workload took 1.304% more cycles.

| Workload | Variant | Base, M cycles | Variant, M cycles | Change | 95% interval | Higher cycles |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| speedtest1 | In-function padding | 708.932 | 704.876 | −0.574% | [−0.784%, −0.364%] | 5/32 |
| speedtest1 | Entry placement | 708.932 | 705.787 | −0.445% | [−0.613%, −0.276%] | 6/32 |
| Lua, five scripts | All dispatch spans aligned | 979.721 | 983.207 | +0.353% | [+0.009%, +0.697%] | 24/33 |

All 426 output checks passed and all 2,322 timed runs had both user counters present without multiplexing. The [full summary](9700x/summary.txt) includes instruction counts and individual Lua workloads. The [raw counter data](9700x/results/runs.tsv) has seven SQLite and five Lua rounds.

## Builds and placement

The compiler is the `znver5` Release build of [7d7620708](https://github.com/buster14a/buster/commit/7d7620708c8d1553f5a73e8bb85c86c091609029), reused from the #3907 task directory after checking that its checkout was clean at that commit. It compiled the #3824 inputs on benchpress, with `--tier1 --lanes 1 -fno-asynchronous-unwind-tables`. The inputs, flags, and verification outputs come from the [#3824 campaign](https://github.com/buster14a/buster-performance/tree/6ab285596/docs/measurements/tier1-handler-unmerge-3824-2026-12-01). `inputs.sha256` records the exact input files.

Both sides use the same Buster `-S` output for the changed translation unit and GNU as to assemble it. The other 32 Lua objects come directly from Buster's object output and are shared. The assembly markers have zero width. The linker resolves all code and jump-table targets normally. The variants are as follows.

- **base** preserves the original assembly layout.
- **aligned** anchors the containing text at a 64-byte boundary. It inserts up to span-length-minus-one bytes immediately before the dispatch labels if the span would cross a cache line. The SQLite gap follows an unconditional jump. In Lua the normal path branches past each gap and tracing through `luaG_traceexec` can fall through it.
- **entry** is a SQLite-only variant. It aligns the containing atom to 64 bytes and uses the first 16-byte-aligned entry phase that keeps the dispatch within a line. The bytes skipped before the function symbol are unreachable. The function's internal layout and length stay the same.

The SQLite span covers the opcode-pointer increment, the VM step increment, the opcode load, the bounds check and the indexed indirect dispatch. Lua's standard GNU C configuration duplicates the fetch and indirect dispatch at its handlers. Each matched Lua span starts with the instruction-word load on the no-tracing path and ends after the indirect jump through `luaV_execute.disptab`. The candidate logs list the span boundaries in the original `-S` output. `layout.tsv` gives the linked function addresses, byte sizes, and the linked address and size of each span in every executable.

## Linked placement and sizes

| Build | Spans inside one line | Dispatch function, bytes | Translation unit `.text`, bytes |
| --- | ---: | ---: | ---: |
| SQLite base | 16/32 | 80,701 | 1,441,037 |
| SQLite aligned | 32/32 | 80,714 | 1,441,101 |
| SQLite entry | 32/32 | 80,701 | 1,441,101 |
| Lua base | 1,582/2,574 | 28,344 | 34,808 |
| Lua aligned | 2,574/2,574 | 28,888 | 35,352 |

The SQLite span is 34 bytes. Its in-function padding is 13 bytes. Entry placement uses a 16-byte prefix following the 64-byte boundary. The entry variant keeps all 17,622 instruction offsets within the function, widths and mnemonics. The assembler adjusts 420 instructions' relative references to other code. Lua's 78 spans per link order range from 24 to 31 bytes, including tails that carry the jump-table address or restore registers before jumping.

The linked `.text` of the marked baseline matched the direct Buster output byte for byte at a control link for each workload. The [control hashes](linked-control.txt) are from the untimed link check. The experiment places padding after compiler code emission. A native entry-phase implementation could emit the prefix before the function symbol and retain record-relative certification and unwind information. A native implementation that inserts padding inside a function would need to propagate the final offsets through branch relaxation, references, unwind, debug information, and `-S` output.

## Measurement

The [#3824 sweep](https://github.com/buster14a/buster-performance/tree/6ab285596/docs/measurements/tier1-handler-unmerge-3824-2026-12-01) used 32 SQLite text paddings spaced 528 bytes apart and the 33 orders for linking the Lua translation units. Order zero is the usual Lua build order. The other orders use `shuf` seeded by the order number. This experiment uses the same layout inputs and the same five Lua scripts.

Benchpress is a Ryzen 7 9700X. The harness used GNU as 2.47, GCC 16.2.1, and perf 7.2.9-1. Each round holds the benchpress lock and pins the processes to logical CPU 2. Speedtest1 creates a fresh database and temporary directory on tmpfs outside the counted region. The warm-up checks the hash from each SQLite executable and the output of each Lua executable against the recorded Clang reference. All timed Lua runs also check output. Variants are rotated within each layout and script, with alternating order for two variants. `perf stat` records user cycles and instructions without multiplexing. Load snapshots go in `busy.txt`.

The summary uses the median across rounds for each workload, variant and layout. Lua's total is the sum of the five script medians in each layout. The reported difference is the mean of `100 × ln(variant/base)` across equally weighted layouts. The interval is a 95% t interval across those layout differences in this campaign. The `Higher/layouts` column counts layouts where the variant took more cycles or instructions. The interval describes variation across layouts within the campaign.

## Compiler verification

The [compiler implementation](https://github.com/buster14a/buster/commit/fb05d3e9f8ede91d49224f6b7f44d9c96c1d77c8) emits the same linked `.text` as the measured SQLite entry variant at each of the 32 paddings. Its direct object and reassembled `-S` output have identical linked `.text`, and the executable produces the expected SQLite verification hash. All 33 Lua translation units have the baseline's `.text`. The SQLite `-g --verify` object and assembly builds succeeded, including reassembly of the latter. `test-tier1-emit` and `test-assembly-output --cross-check` passed. The [native check script](scripts/native-check.sh) and the logs in [9700x](9700x/) record these checks.

## Reproduction on benchpress

Use the compiler and inputs identified above. Put the compiler at `source/build/compiler` and the input tree at `inputs`. Copy the scripts beside those directories. Each build command below takes place under `~/buster-fast-bench/exclusive.sh`, following the [benchpress guide](https://github.com/buster14a/buster/blob/main/docs/commands/benchpress.md).

1. Run `./campaign.sh prepare` to initialize the result files and generate the link orders.
2. Run `./compile-inputs.sh sqlite` and `./compile-inputs.sh lua` in separate holds.
3. Run `./build-variants.sh st` and `./build-variants.sh lua` in separate holds.
4. Run `./campaign.sh run st 7` and `./campaign.sh run lua 5`. The script takes the lock per link or measurement round.
5. Compile `summarize.c` with `cc -std=c17 -O2 -Wall -Wextra -Werror -lm` (put `-lm` after the source) and pass `results/runs.tsv` on standard input.
