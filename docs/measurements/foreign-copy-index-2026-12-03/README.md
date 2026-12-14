# Foreign ELF copy relocation lookup

The linker resolves direct references to data in a shared library by giving the executable a copy, exporting its aliases at the same address. This change indexes copied addresses within their supplying libraries and collects aliases in one scan per participating library. Each executable below was built using both compiler revisions and compared byte for byte.

| Fixture | COPY relocations | Measured pairs | Baseline wall (ms) | Changed wall (ms) | Baseline copies (ms) | Changed copies (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| One copied data object | 1 | 40 | 0.6080 | 0.6143 | 0.0030 | 0.0030 |
| System glibc | 4 | 40 | 0.6217 | 0.5708 | 0.0050 | 0.0040 |
| Sparse references, two DSOs | 128 | 10 | 0.8488 | 0.8239 | 0.0850 | 0.0130 |
| Dense references, two DSOs | 4,096 | 10 | 7.5099 | 2.6368 | 5.2355 | 0.3525 |

The 4,096-copy case took 64.9% less time end to end. Its copy phase was 14.9× faster. On the same input, four additional alternating pairs of `perf stat` runs recorded median user-space retired instructions of 181.1 million and 31.1 million and median cycles of 37.43 million and 8.86 million, respectively.

## Inputs and verification

- The small input copies one object from a DSO with 4,098 exported names. Each data object has a weak alias.
- The system glibc control copies `stdout`, `stderr`, `optind` and `environ`. It also checks that the imported `__environ` alias has the same address as `environ`.
- The middle input copies 64 objects from each of two libraries, with 2,048 unreferenced objects per library. The large input copies all 2,048 objects from each library. The libraries have identical layouts and store different contents. In the large input, the first data object has donor address `0x372c8` in both libraries.
- All generated programs check each copied value and the addresses of directly referenced aliases at runtime. LLD 23.1.1 linked an independently executed reference for each fixture. For every warmup and timed invocation, `cmp` checked output bytes against the first baseline, `readelf -Wr` verified the COPY count, and the system loader ran the executable.
- The patch passed `test-foreign --cross-check`, including all 378 copy-relocation checks. The default GCC and Clang foreign-link corpus also passed all 364 checks against ld.lld and mold.

## Measurement protocol

The machine was an AMD Ryzen 7 9700X running Linux 6.18.50-2-lts and glibc 2.44. The compiler builds used the project's pinned Release toolchain with `BUSTER_HOST_ARCH=znver5`. Each command held the shared benchpress lock for one run and used one linker lane pinned to logical CPU 2. The timer measured from before fork through waitpid. Sampling host load and checking the output occurred outside that interval. The table shows medians of individual process invocations.

Pair zero is the warmup. Odd pairs ran the changed compiler first, and even pairs ran the baseline first. The two sub-millisecond controls used forty measured pairs to characterize startup-time variation. The other fixtures used ten measured pairs. The timings file includes every pair, each build's internal convert/copies/write timings, and the emitted ELF hash. The compressed load file contains before/after load averages and the busiest processes (`cpu-sample CPU %CPU PID elapsed-seconds command`). The counter runs used the large fixture and the same CPU affinity with `perf stat -x, -e cycles:u,instructions:u,branches:u,branch-misses:u`.

| Compiler | Commit | Built executable SHA-256 |
| --- | --- | --- |
| Baseline | `a86d7d8aaef9a7c14763f084865cd48491c21cd7` | `c04a71ee4fadc1010fa56c758f8dc5eb87c6d6d6e46adf961595a41b0c9ab614` |
| Copy index | `8873fe13ecf2cf588f1efe9fa2ce817a035ff103` | `1c8046b4ac47da29514abc614caa5734807ec4b89c41e4519067150556d6f10a` |

## Reproduction

Set `record` to this directory's absolute path and `compiler` to the absolute path of a Release build. Use a fresh directory per size. The generator arguments are copied objects per library, number of libraries, and unreferenced objects per library. The monotonic timer is shared with the previous linker campaign. [Timer source](https://github.com/buster14a/buster-performance/blob/e7df73b1e3212ecb0de0c4ec770ab5ba65877789/docs/measurements/linker-section-index-and-array-priorities-2026-12-02/measure.c)

```sh
cc -O2 "$record/generate.c" -o gen
cc -O2 "$timer_source" -o measure
./gen 2048 2 0   # middle: 64 2 2048 ; small: 1 1 2048
as main.s -o main.o
for s in lib*.s; do
    stem=${s%.s}
    as "$s" -o "$stem.o"
    ld.lld -shared -soname "$stem.so" "$stem.o" -o "$stem.so"
done
taskset -c 2 ./measure "$compiler" link-foreign --time --lanes=1 -pie -dynamic-linker /lib64/ld-linux-x86-64.so.2 -o out main.o lib*.so
LD_LIBRARY_PATH=. ./out
readelf -Wr out
```

For the glibc control, assemble `libc-control.s` as `main.o` and substitute the path from `cc -print-file-name=libc.so.6` for the generated libraries.
