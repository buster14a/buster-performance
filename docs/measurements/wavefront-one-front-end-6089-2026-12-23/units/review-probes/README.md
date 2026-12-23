# Wavefront front-end review probes

These are correctness checks of [buster at 2f5b6515f](https://github.com/buster14a/buster/tree/2f5b6515f) and the published [experiment removing the first lowering](https://github.com/buster14a/buster-performance/blob/main/docs/measurements/wavefront-opt-stage0-5520-2026-12-22/scripts/no-first-lowering.patch). The shared-reader prototype is still a proposal. I used an Intel Xeon Platinum 8573C with Clang 22.1.8 to build the host drivers at `-O1`. I took no timings.

## Results

- `observations.tsv` contains 21 small programs in five modes. Each row has the exit status, whether a fresh output object appeared and the driver's messages. The `probes/` directory contains the complete sources. Several are intentionally invalid.
- `tokens.tsv` contains all 275 bad and 106 good [token fixtures](https://github.com/buster14a/buster/tree/2f5b6515f/tests/wavefront/diag). The entries show status, object presence and diagnostic after stripping the driver and filename prefix. All 1,143 results matched the corresponding columns in [checks.tsv](https://github.com/buster14a/buster-performance/blob/main/docs/measurements/wavefront-opt-stage0-5520-2026-12-22/results/checks.tsv). Only the driver without the first pass accepted 59 of the invalid inputs. All accepted the 106 controls. The measurements provide names and outcomes for 70 other inputs. I did not reproduce those original 70 sources.
- `load-code.txt` contains the disassembly and SHA-256 of each strict build's `.text` for the three `p-*.c` probes. All three are byte-identical. An IR test should check the access opcode, width, volatility and memory order before code generation.

## Cases to keep in the design

| Programs | Observed behavior at the pinned revision |
| --- | --- |
| `late`, `late_param_decl` | `wf-cc` reports undeclared `y`. The optimizer writes a verified object even with the first lowering. A preceding declaration or a local binding works in both drivers (`early_extern`, `late_shadow`). |
| `static_val`, `static_read` | With a parameter as the initializer, only the optimizer reports the invalid static initializer. With a global source both drivers report it. Clang and GCC reject the parameter case. |
| `strict`, `strict_vla` | The original drivers report a misplaced `break`. Removing the first pass hides that diagnostic under `--opt-strict`. Ordinary fallback still finds it. `fallback` and `strict_first` are valid controls for optimizer refusal. |
| `dead`, `generic`, `unevaluated` | The failing assertion in the unused static inline function does not fire. |
| `deadcalled`, `afterret`, `static_ref`, `indirect` | The assertion fires in both original drivers. Removing the first pass loses it. `static_ordinary` also shows why an unused plain static function needs a separate control. |

Clang 22.1.8 and GCC 14.2.0 both reject `late.c`, `static_val.c` and `strict.c` under `-std=c17 -pedantic-errors -fsyntax-only` and accept `early_extern.c`.

## Reproduction

The commands below assume a source tree at the pinned commit, Bash, and the published patch saved as `no-first-lowering.patch` at its root. The patch is applied to an alternate include directory. Driver names match the modes in the tables.

```bash
flags=(-O1 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -fno-strict-aliasing -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc)
clang "${flags[@]}" tools/wavefront/wf_cc.c -o wf-cc
clang "${flags[@]}" tools/wavefront/wf_opt_cc.c -o wf-opt
mkdir -p nopath/buster/compiler
patch --batch -p1 --output=nopath/buster/compiler/c_wavefront_opt_codegen.c < no-first-lowering.patch
clang -Inopath "${flags[@]}" tools/wavefront/wf_opt_cc.c -o wf-nofirst
```

With this folder extracted under that tree, run each file as a separate unit. These commands illustrate the five modes for `strict.c`. Choose a fresh output path for each run. Expected errors have exit status 1.

```bash
f=wf-6089/probes/strict.c
./wf-cc -c "$f" -o cc.o
./wf-opt -O2 --opt-list --opt-verify -c "$f" -o opt.o
./wf-opt -O2 --opt-list --opt-verify --opt-strict -c "$f" -o strict.o
./wf-nofirst -O2 --opt-list --opt-verify -c "$f" -o nofirst.o
./wf-nofirst -O2 --opt-list --opt-verify --opt-strict -c "$f" -o nofirst-strict.o
```

For the token fixtures, use the three modes without `--opt-strict`, omit `--opt-list --opt-verify` and add `-isystem "$(clang -print-resource-dir)/include"` for the host's headers. Split each non-comment line at its first `|` and expand only literal `\n` pairs to line breaks.
