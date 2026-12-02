# Tier 1 scalar rotates in SQLite

SQLite 3.53.2 generated 16 MiB through its public `sqlite3_randomness` API in 36.946 ms with scalar rotate selection, down from 43.876 ms on the Ryzen 7 9700X. Both executables use the complete SQLite amalgamation compiled with Buster Tier 1 for baseline x86-64. The driver seeds SQLite's PRNG to 12345 and requests 1,024 blocks of 16 KiB.

| Metric | Baseline | Rotate selection | Change |
| --- | ---: | ---: | ---: |
| Median wall time | 43.876 ms | 36.946 ms | −15.79% |
| Median user cycles | 242.218 M | 203.605 M | −15.94% |
| Retired instructions per process, approximately | 1,042.53 M | 790.88 M | −24.14% |
| Bytes in `sqlite3_randomness` | 2,030 | 1,742 | −288 |
| Static instructions implementing its 32 rotates | 32 SHL + 32 SHR + 32 OR | 32 ROL | −64 instructions |

The timed driver takes one byte from each block for a checksum. The verification mode writes every byte. Both Tier 1 builds and Clang 23.1.4 at `-O0` produced a byte-identical stream. Its SHA-256 is `116af064a3378dfeafe444d32fc22335aaad8cb408b30ff82786e56e21db086b`. The two Tier 1 function disassemblies also show one redundant load removed per rotate site. [Before](base-randomness.asm) · [After](changed-randomness.asm)

Each process ran on CPU 2 under the benchpress exclusive lock. Buster's `time-runs` interleaved two copies of each executable over 15 rounds after two warmups. The 30 observations per build cover one link layout and include process startup. This measurement exercises SQLite's random-byte API. [Raw runs and counters](timings.txt)

The selector's native tests cover 32- and 64-bit registers, implicit one-bit and immediate-byte encodings in both directions. The 9700X instruction harness measured those eight forms at one cycle of latency and one retired macro-op. The logged run used seven passes of 10,000 iterations. [Instruction measurements](zen5.log)

## Reproduction

The Buster baseline is `5b29d9efe983af16dbaa6730c874aca13ba6e434` and the rotate change is `b19e31e4d4ff400922df7aca7c272853fa5e69ce`. Both compilers used `BUSTER_DEBUG_INFO=0 ./build.sh --config Release` and Clang 23.1.4. Use the sqlite3.c and sqlite3.h from [SQLite 3.53.2](https://www.sqlite.org/2026/sqlite-amalgamation-3530200.zip). The measured sqlite3.c SHA-256 is `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`. Set `SQLITE` to that directory, `BASE_COMPILER` and `CHANGED_COMPILER` to the release compilers, and put Clang 23.1.4 on PATH.

```bash
export BUSTER_CLANG_RESOURCE_DIR="$(clang -print-resource-dir)"
flags=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE)
clang -O2 -Wall -Wextra -Werror -I "$SQLITE" -c randomness.c -o driver.o
"$BASE_COMPILER" --tier1 --lanes 1 -march=x86-64 "${flags[@]}" -c "$SQLITE/sqlite3.c" -o base.o
"$CHANGED_COMPILER" --tier1 --lanes 1 -march=x86-64 "${flags[@]}" -c "$SQLITE/sqlite3.c" -o changed.o
clang -O0 "${flags[@]}" -c "$SQLITE/sqlite3.c" -o reference.o
for build in base changed reference; do
    clang -no-pie driver.o "$build.o" -lm -o "$build"
    "./$build" verify > "$build.out"
done
cmp reference.out base.out && cmp reference.out changed.out
```

With the benchpress lock metadata set, run the timing tool from Buster commit `a847fd0e625358fe201e364f709a91a5545fdc18`.

```bash
~/buster-fast-bench/exclusive.sh timeout 120 taskset -c 2 "$TIMING_COMPILER" time-runs \
    --build before ./base --build after ./changed --copies 2 --warmups 2 --runs 15 --list timed
```
