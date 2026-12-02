# Tier 1 entry dispatch on Zen 5 (#3907)

[The first campaign](https://github.com/buster14a/buster-performance/tree/d35ffa557ca871082c767dcb5475b72db8e2b852/docs/measurements/tier1-lua-frontend-3907-2026-12-02) measured the original pairs on the Ryzen 7 9700X. The fast `luaD_precall` variant reduced ALU-token dispatch stalls. For `OP_IDIVK`, restoring the stack store at fixed instruction addresses recovered op delivery. This follow-up tests a three-byte Tier 1 rule for the call entry and separates the number of NOPs from their total length.

## Assembly probe

The probe uses the first record's `7d7620708c8d1553f5a73e8bb85c86c091609029` `--tier1 -S` baseline, Lua 5.4.8, identical inputs and the same 33 padded object orders. The screening variants operate on prologues with four through six callee-saved pushes, a stack subtraction, one register copy and a forward jump. Each variant links from the same seed and runs on CPU 2 under the benchpress lock. Every run compares its output to the Clang reference.

| Variant | `calls.lua` cycle change | 95% half-width |
| --- | ---: | ---: |
| One one-byte NOP | +0.04% | 0.89% |
| Two one-byte NOPs | −0.15% | 1.05% |
| Three one-byte NOPs | −3.04% | 0.99% |
| Four one-byte NOPs | −1.82% | 0.97% |
| Three three-byte NOPs | −2.57% | 1.04% |
| Relocate the register copy | −0.12% to +1.00% | 0.77% to 1.09% |
| LEA for the stack adjustment | +0.90% | 0.68% |
| Parameter-fill guard falls through on entry | −0.18% | 0.84% |

A separate round compared three `90` bytes to a single `0f 1f 00` NOP, with equal instruction addresses from the end of the three-byte slot onward. The single NOP takes **3.13% more cycles** (+2.26% to +3.99%), slower at 30 of 33 orders. The aggregate mean ALU-token stall count moves from 26.52 M for the single NOP to 22.45 M for the three NOPs. Front-end-empty slots are effectively flat. The count of executed NOPs at this site changes the measured dispatch behavior independently of total bytes and subsequent addresses. The counter reports resource stalls without identifying the internal grouping of those ops.

## Compiler rule

`entry-padding.patch` applies to `598d18efc721f078318b283f5b825110b502cf0e`. The implementation is commit `7cfd70c820a2c047c36665eef7340b020dabe0c7` in `buster14a/buster`. In the Tier 1 CFG emitter, an entry with five callee-saved pushes, one encodable `sub rsp, imm8`, one register copy into a saved register and a non-fall-through direct jump gets three separately encoded one-byte NOPs before that jump. The emitted-code certificate checks such entry-tail records for the exact non-branch NOP form and walks past them without changing its tracked state. The padding sits after the prologue's unwind events.

The native object and assembly compiled with `--verify` both contain `90 90 90` before `luaD_precall`'s jump. Among the Lua runtime inputs, the only changed assembly unit is `ldo.c`, at `luaD_precall` and `luaD_pretailcall`. The unpadded Lua executable's `.text` is 273,636 bytes in both builds. speedtest1's assembly is identical and the unpadded `.text` is 1,441,293 bytes in both builds.

## 9700X qualification

The full compiler comparison used three repeats per layout and took the median at each layout. Lua total is the sum of the five script medians within each order. All 32 pairs of speedtest1 executables have matching SHA-256 digests. Lua stdout matches the Clang reference for every timed run, and all 64 speedtest1 verification hashes match.

| Workload | Cycle change | 95% interval | Slower layouts |
| --- | ---: | ---: | ---: |
| `calls` | -3.27% | -4.13% to -2.41% | 4/33 |
| `tables` | +0.14% | -0.31% to +0.59% | 18/33 |
| `strings` | -0.22% | -0.73% to +0.29% | 17/33 |
| `arithmetic` | -0.09% | -0.46% to +0.29% | 17/33 |
| `closures` | +0.41% | +0.04% to +0.78% | 22/33 |
| Lua total | -0.28% | -0.50% to -0.06% | 8/33 |
| speedtest1 | +0.06% | -0.12% to +0.24% | 21/32 |

`calls.lua` gains in 29 of 33 orders. The aggregate Lua total improves. `closures.lua` is 0.41% slower in this campaign. The byte-identical speedtest1 pairs measure within timing noise.

`test-tier1-emit`, `test-tier1-pipeline`, `test-ir-optimize` and `test-check-debug --cross-check` pass. The pinned c-testsuite subset passes 220/220 cases and its Tier 1 code-size bound. The SQLite and Lua corpus size bounds also pass. The raw record contains 1,710 `perf stat` captures, the lock logs and the native entry disassembly with `--verify`.

## Reproduction

Use the [benchpress guide](https://github.com/buster14a/buster/blob/main/docs/commands/benchpress.md) and the [first campaign's fixture and padding inputs](https://github.com/buster14a/buster-performance/blob/d35ffa557ca871082c767dcb5475b72db8e2b852/docs/measurements/tier1-lua-frontend-3907-2026-12-02/REPRODUCE.md). Lua 5.4.8 is MIT, copyright © 1994–2025 Lua.org, PUC-Rio. The scripts use one scratch subdirectory beneath the first campaign's scratch directory. The parent's `settings.sh`, `pad.py`, `orders.txt`, and its old `current-obj/main` and `exe/lua-main-*` files supply the screening baseline and workload locations. Copy the scripts and `entry-padding.patch` to the scratch subdirectory's top level and keep the `assembly/` directory alongside them. Run `screening.sh` and `screen-round.sh 0` under separate holds. Build the equal-width control with `screening.sh long1`, then run `single-round.sh 0` under its own hold. From the follow-up subdirectory, build the compiler baseline with `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release` under the lock, with the compiler checkout at `compiler`. `build-and-run.sh` copies the baseline, applies the patch, builds the modified compiler and runs both across the Lua orders and speedtest1 paddings. `verify-code.sh` and `verify-size.sh` run the machine and correctness checks under their own holds. The original campaign's `analyze.c` reads the `perf stat` format in `runs` and reports the paired intervals.
