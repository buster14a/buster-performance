# Tier 1 signed division by powers of two

Nine C loops went from one hardware divide per element to zero. On the Ryzen 7 9700X, their median wall time fell by 65.3% to 80.5%. Each loop sums the quotients or remainders of a signed input array. The nine function bodies together grew from 382 to 384 bytes.

| Loop | Type and operation | Before (ms) | After (ms) |
| --- | --- | ---: | ---: |
| q32 | 32-bit division by −8 | 37.054 | 12.709 |
| r32 | 32-bit remainder by −8 | 36.882 | 12.812 |
| q64 | 64-bit division by −8 | 60.653 | 12.254 |
| r64 | 64-bit remainder by −8 | 59.841 | 11.656 |
| q40 | 64-bit division by −2⁴⁰ | 42.448 | 11.529 |
| r40 | 64-bit remainder by −2⁴⁰ | 42.449 | 13.094 |
| rwide | 64-bit remainder by −2³² | 42.632 | 12.258 |
| qmin | 64-bit division by −2⁶³ | 42.446 | 11.524 |
| rmin | 64-bit remainder by −2⁶³ | 42.444 | 13.080 |

Each timed process makes 8,192 passes over 4,096 deterministic inputs. The medians include process startup. The run used two warmups and 11 measured rounds over two copies of each executable, pinned to CPU 2 under the shared lock. The 22 observations per build cover one link layout. Raw times, user cycles, retired instructions and exit statuses are in [timings.txt](timings.txt).

The untimed driver checks each kernel on an empty input, on each input individually and on the whole array. Its 36,882 output lines matched Clang at `-O0` for both builds. The standard size check also passed. All 34 Lua 5.4.8 objects and the pinned SQLite amalgamation object from `measure-tier1-programs --sizes-only --check-code-size=lua` were byte-identical across the two builds.

## Reproduce

The baseline is Buster commit `5b29d9efe983af16dbaa6730c874aca13ba6e434`. The updated compiler commit is `a3ccd005f727a3ad223d7a607cbd11b251f491b8`. Both compilers used `BUSTER_DEBUG_INFO=0 ./build.sh --config Release` and the repository's Clang 23.1.4. The generated kernels target baseline x86-64. The driver and each kernel object were separate translation units.

From the directory containing the two C files, set `BASE_COMPILER` and `CHANGED_COMPILER` to the release builds and put Clang 23.1.4 on PATH.

```sh
"$BASE_COMPILER" --tier1 --tier1-function-sizes -march=x86-64 -c kernels.c -o base.o
"$CHANGED_COMPILER" --tier1 --tier1-function-sizes -march=x86-64 -c kernels.c -o changed.o
clang -O2 -Wall -Wextra -Werror -c driver.c -o driver.o
clang -O0 -c kernels.c -o reference.o
for build in base changed reference; do
    clang -static driver.o "$build.o" -o "$build"
    "./$build" > "$build.out"
done
cmp reference.out base.out && cmp reference.out changed.out
```

On benchpress, with the session's lock metadata set in the environment, run the generated executables with the timing tool from Buster commit `a847fd0e625358fe201e364f709a91a5545fdc18` (set `TIMING_COMPILER` to that build).

```sh
~/buster-fast-bench/exclusive.sh timeout 120 taskset -c 2 "$TIMING_COMPILER" time-runs \
    --build before ./base --build after ./changed --copies 2 --warmups 2 --runs 11 \
    --list 0 --list 1 --list 2 --list 3 --list 4 --list 5 --list 6 --list 7 --list 8
```

| Artifact | SHA-256 |
| --- | --- |
| kernels.c | 5f9eaae7e34005837b45ad903af1ab51b41e38a393ecc6239554594b3b72eae1 |
| driver.c | de8980531383a67396a3abc58d81bf60cbf27e13ac0519a6cc1706b5423df0b4 |
| base.o | 534423f3dde6f28dcefa48bfff8698e9284d07b7584a499a862a4c181a0708ed |
| changed.o | 2a2475f803022785e6ac2b3ca45397a26861b7b6c94066035587f2ab6ffcb999 |
| base executable | 4b993596ce7c12640e792d8afb8097ec375b22979c69d0221d8934fcafa505ab |
| changed executable | 9e8e5505b1702b9815533ef0771a0fd3b95ddd54057ae330b6774df9a649f20b |
