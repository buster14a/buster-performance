# Where the original Tier 1 lexer spent 43.795 instructions per byte

[Issue 1344](https://github.com/buster14a/buster/issues/1344) reported the compiler's vector lexer at commit `e6c4fc3c668678a3e552dafac3b48fe3453fad33`. The original Benchpress working directory was gone. This replay rebuilt the historical compiler and its benchmark translation unit using the [archived source, flags and corpus](https://github.com/buster14a/buster-performance/tree/main/docs/measurements/tier1-inline-1282-2026-11-04). The frozen file set contained 786 files, 41,529,578 bytes and 5,795,124 tokens. The vector and scalar lexers agreed on every file. The 21-pass Ryzen 7 9700X median was **43.795 instructions/byte and 27.903 cycles/byte**, against 43.795 and 27.914 in the original complete self-host.

## Where the instructions went

Ten passes through the unmodified historical vector entry point on CPU 2 produced 90,937 samples at a period of 200,003 retired user instructions. The samples attributed 48.68% to `classify`, 23.08% to `tokenize_chunks`, 22.36% to `write_chunk` and 4.45% to `scan_lines`. Sampling was enabled after corpus loading and warm-up, and disabled before exit. The annotated native disassembly and raw counter data are in `native/raw.tar.gz`. Interrupt skid concentrates samples on particular machine instructions. The table below uses basic-block execution counts to attribute individual instructions.

We linked the very same Tier 1 lexer object to a counting driver. LLVM BOLT 19.1.7 instrumented its control-flow edges on a cloud x86-64 host. One pass over the frozen corpus gave the same token stream digest with and without instrumentation. The counted functions from the original translation unit account for **43.490 instructions/byte**. The native benchmark metric also includes the caller and code outside that unit.

| Cause | Instructions/byte | Share of counted lexer instructions |
| --- | ---: | ---: |
| Scalar stores building vectors on the stack | 17.602 | 40.47% |
| Vector loads immediately following that construction | 0.656 | 1.51% |
| Other vector moves | 4.282 | 9.85% |
| Vector or mask computation | 1.966 | 4.52% |
| Address calculation | 1.785 | 4.10% |
| Other scalar stores to known stack addresses | 1.551 | 3.57% |
| General register moves | 1.191 | 2.74% |
| Other stack accesses | 1.164 | 2.68% |
| Other vector loads from the stack | 0.711 | 1.63% |
| Vector stores to the stack | 0.661 | 1.52% |
| Mask transfers | 0.432 | 0.99% |
| Calls, returns, pushes and pops | 0.180 | 0.41% |

`blocks/instruction-classes.tsv` includes the remaining scalar work, immediates, loads and branches. The construction count requires scalar stores within the exact bytes of a subsequent stack-vector load, with every byte covered. The classifier follows register copies and stack addresses within a basic block. It conservatively leaves unproven cases in the other classes. On the 9,076-byte control, independent single-stepping through the original function and its callees matched **all 8,366 address counts, 398,118 instructions in the unit**. The control and full-corpus classifications use the same procedure.

The dominant construction work is tracked in [2742](https://github.com/buster14a/buster/pull/2742), [2789](https://github.com/buster14a/buster/pull/2789) and [2744](https://github.com/buster14a/buster/issues/2744). Upper-register allocation and scalar-built vectors have their own [3625](https://github.com/buster14a/buster/issues/3625) and [3641](https://github.com/buster14a/buster/issues/3641) records. [PR 3651](https://github.com/buster14a/buster/pull/3651) addresses a remaining mask round trip. Its current-source measurement is separate from the frozen profile.

## Reproduction

`native/run.sh` rebuilds the historical lexer translation unit and runs its interleaved benchmark. The gated driver uses the unchanged compiled function, exported under the name `historical_tokenize`. To reclassify the sampled addresses, extract the native archive beside `profile-summary.py` and run the script.

For the block analysis, compile `blocks/count-driver.c` with Clang 23 at `-O2 -march=native -ffunction-sections -fdata-sections`, including the original source directory and linking the renamed object with `-no-pie -Wl,--gc-sections,--emit-relocs`. Run `llvm-bolt count-driver --instrument --conservative-instrumentation --instrumentation-file=ABSOLUTE_PATH -o counted` and compare the original and instrumented programs' output on the frozen corpus. Print the original blocks with `llvm-bolt count-driver --data PROFILE --infer-fall-throughs --fix-block-counts --print-profile -o scratch`. The archived block listing, objects, full and single-file control profiles, and address counts can be inspected locally. Extract `blocks/raw.tar.gz` beside the Python scripts, then run `count-blocks.py`, `count-blocks.py small-profile.log small-counts.tsv`, `validate-counts.py` and `classify-counts.py`.
