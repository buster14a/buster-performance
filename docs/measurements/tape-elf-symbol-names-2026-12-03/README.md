# Tape ELF string-table work

The base made 5,207 sizing visits before writing SQLite's string table. The candidate made zero. Both wrote the same 54,014 bytes. The ELF writer called `strlen` on 2,940 names at the base and on 121 names at the candidate. [Compiler change](https://github.com/buster14a/buster/commit/cfdea2cbc9a2749d0a658f5423dbc92098e4c3e4)

The experiment compares Buster revisions `1f3e40a0dd37e261a7a8f462b1d966a86c11af8d` and `cfdea2cbc9a2749d0a658f5423dbc92098e4c3e4`. A vector Debug build with the project's pinned Clang 23.1.4 produced the objects. The measurements count compiler work and logical arena reservations.

## Reproduction

1. Create a checkout at each revision. Before applying the counter patches, run the change's `tools/ci/compile-count.sh` with the check subcommand, the two checkouts, a corpus prepared by `tools/ci/fetch-corpus.sh`, and a fresh output directory. Use `BUSTER_HOST_ARCH=vector`. The three-run verdicts are in `compile-count.txt`.
2. In each checkout, apply its counters patch with git apply, then run the build below. Compile each input with the resulting compiler in the same directory, with the same source path and arguments. The plain tape writer prints the six counters to standard error.
3. For sqlite, use the pinned `sqlite3.c` and the precise defines, predefines and include paths from the count function in `tools/ci/compile-count.sh`. For header, use that same command with the two-line source below in place of `sqlite3.c`. Compile the generated inputs with `--tape -c` and no additional options.

~~~sh
BUSTER_HOST_ARCH=vector ./build.sh --config Debug --jobs 3

printf '#include "sqlite3.h"\nint wrapper(void) { return sqlite3_libversion_number(); }\n' > header.c

awk 'BEGIN {
    for (k = 0; k < 114; k++) pad = pad "x"
    for (i = 0; i < 65536; i++) printf "extern int header_%05d_%s;\n", i, pad
    print "int run(void) { return 19; }"
}' > declarations.c

awk 'BEGIN {
    for (k = 0; k < 80; k++) pad = pad "x"
    for (i = 0; i < 16000; i++) printf "int exported_%05d_%s;\n", i, pad
    print "int run(void) { return 19; }"
}' > emitted.c
~~~

In `writer-counts.tsv`, `sizing_rows` counts visits to the base's preliminary symbol scan. The name-byte column sums the lengths including NUL of names passed to `strlen` in the ELF writer. The reservation is rounded to 4,096-byte pages within Buster's existing virtual arena. Extensions count contiguous additions after the initial page.

`object-sha256.tsv` compares complete objects from the uninstrumented compilers. Each object carried the tape producer tag. Each debug object passed `llvm-dwarfdump --verify`. Absolute source and working-directory paths affect debug digests, so use matching paths across a replay's two revisions.

## Locked Ryzen 7 9700X

The candidate retired about 118,687 fewer user instructions per SQLite compile (0.076%). All 21 objects were byte-identical. The elapsed-time difference is smaller than the base-to-copy difference.

| Workload | Base median (ms) | Candidate median (ms) | Identical base copy (ms) | All samples |
| --- | ---: | ---: | ---: | --- |
| Compile the frozen SQLite amalgamation | 13.961 | 13.846 | 13.821 | [Receipt](benchpress/sqlite/README.md) |

The base copy retired only 70.5 more user instructions than the base in the median. The size of the virtual-arena reservation on the unused-declarations case is recorded above.

Each row includes one warmup per binary and six measured runs per binary in balanced order. Each invocation separately acquired the host lock. Each receipt links the result to exact input and build hashes, raw hardware counters, output checks and host load.

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
