# Compact address advances in tape DWARF line tables

A debug compile of the frozen SQLite amalgamation wrote 91,599 bytes of DWARF line information, down from 108,646 bytes. LLVM and GNU readelf decoded identical rows on the two revisions. [Compiler change](https://github.com/buster14a/buster/commit/a6d46ffdd476122ab13f50d6fa43cf20028fa316)

| Inputs compiled by the tape path | Units | Rows including sequence ends | Base line bytes | Candidate line bytes |
| --- | ---: | ---: | ---: | ---: |
| SQLite amalgamation | 1 | 51,419 | 108,646 | 91,599 |
| Lua 5.4.8 | 34 | 11,958 | 48,664 | 44,521 |
| musl | 24 | 4,872 | 20,698 | 19,330 |

All 59 tape objects had identical section payloads outside `.debug_line`, including machine code, debug entries and relocations. All 12 inputs that used the existing fallback produced byte-identical complete objects. `measurements.tsv` records every input, its actual producer, the decoder's row count and digest, and opcode counts. Every byte removed corresponds to one use of `DW_LNS_const_add_pc`. The external decoder digest covers the printed LLVM table starting at its Address header. Paths recorded in debug output depend on the working directory and sources.

## Reproduction

Compare `a86d7d8aaef9a7c14763f084865cd48491c21cd7` with `a6d46ffdd476122ab13f50d6fa43cf20028fa316`. In each checkout build the vector Debug compiler with pinned Clang 23.1.4. Set `base` and `head` to the two absolute checkout paths, `records` to this directory and `corpus` to the absolute destination used by Buster's `tools/ci/fetch-corpus.sh`. Use one common working directory and the same absolute source paths when invoking the compilers. Use the full path to the pinned llvm-dwarfdump when it is outside PATH.

~~~sh
BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 3
~~~

The SQLite invocation below uses the defines and frozen headers of the repository's standard compile count. The same flags apply to shell.c.

~~~sh
for tree in "$base" "$head"
do
    "$tree/build/compiler" --lanes 1 --predefines "$corpus/provenance/gnu17-pinned-predefines.txt" \
        --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc \
        -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" \
        -isystem "$corpus/headers/usr/include" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 \
        -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$corpus/sqlite" --tape -g -c \
        "$corpus/sqlite/sqlite3.c" -o "$tree/build/sqlite-lines.o"
    readelf -WS "$tree/build/sqlite-lines.o"
    readelf -p .comment "$tree/build/sqlite-lines.o"
    llvm-dwarfdump --verify "$tree/build/sqlite-lines.o"
    llvm-dwarfdump --debug-line "$tree/build/sqlite-lines.o" | sed -n '/^Address  /,$p' > "$tree/build/llvm-rows.txt"
    readelf -W --debug-dump=decodedline "$tree/build/sqlite-lines.o" > "$tree/build/gnu-rows.txt"
done
cmp "$base/build/llvm-rows.txt" "$head/build/llvm-rows.txt"
cmp "$base/build/gnu-rows.txt" "$head/build/gnu-rows.txt"
~~~

Lua used all 34 C files in the stock 5.4.8 src directory. Buster's `tools/ci/hosted-offline.sh` pins the tarball to SHA-256 `4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae`. Use the same compiler, predefines, target and frozen system include flags as SQLite, with `-I` for Lua's src directory and its own source file. Omit the SQLite macros.

The 35 musl inputs are named in the receipt, relative to `$corpus/libc/musl/src`. Use the same compiler, predefines, target and `-march` with `-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700`. Supply these include directories in order, substituting the two absolute roots.

~~~sh
musl="$corpus/libc/musl"
gen="$corpus/musl-generated/obj"
# Include arguments to the compiler
# -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$gen/src/internal"
# -I "$musl/src/include" -I "$musl/src/internal" -I "$gen/include" -I "$musl/include"
~~~

## Line-program boundaries

The standalone C harness exercises batches of one through eight rows, same-file batches and file changes, prologue markers, signed line deltas including −8,193 and +8,192, address steps from 0 to 150, and larger addresses around the two-byte ULEB boundary. It decodes every row and independently checks the expected use of the constant advance. Across 192,168 rows per revision the base wrote none, and the candidate wrote 20,808. The normal compiler entry points and both external DWARF readers supply the independent corpus checks above.

Use Bash in each checkout. Set `clang` to the pinned compiler executable and invoke the resulting helper with `base` or `head` as appropriate.

~~~sh
mapfile -d '' -t flags < <(BUSTER_HOST_ARCH=vector ./build.sh print-compile-flags --config Release)
"$clang" "${flags[@]}" -O1 -g0 -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -Isrc -Isrc/buster/compiler "$records/row-boundaries.c" -lm -o build/check-row-boundaries
build/check-row-boundaries head
~~~

## Locked Ryzen 7 9700X

The output-size improvement reproduces across the SQLite, Lua and musl corpus above. The native compile-time measurements depend on the initial state of the output file.

| Workload | Base median (ms) | Candidate median (ms) | Identical base copy (ms) | All samples |
| --- | ---: | ---: | ---: | --- |
| Alternating objects of different sizes on Btrfs | 15.916 | 30.208 | 15.797 | [Receipt](benchpress/sqlite/README.md) |
| Fresh Btrfs object | 16.052 | 15.786 | 15.845 | [Receipt](benchpress/sqlite-new/README.md) |
| Rebuild of own same-sized Btrfs object | 15.815 | 15.746 | 15.808 | [Receipt](benchpress/sqlite-rebuild/README.md) |
| Alternating objects on tmpfs | 15.694 | 15.583 | 15.647 | [Receipt](benchpress/sqlite-tmpfs/README.md) |

The original alternating-file test made every measured candidate overwrite the larger baseline object. Buster’s tape writer calls `ftruncate` after `writev` when the destination is longer than the new object. Median candidate CPU time in that run was 15.56 ms. Rebuilding each binary’s own object, creating a new file, and writing to tmpfs removed the large wall-time difference. The evidence supports an output-size reduction, with a one-time cost observed when replacing a larger Btrfs file.

Each row includes one warmup per binary and six measured runs per binary in balanced order. Each invocation separately acquired the host lock. Each receipt links the result to exact input and build hashes, raw hardware counters, output checks and host load.

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
