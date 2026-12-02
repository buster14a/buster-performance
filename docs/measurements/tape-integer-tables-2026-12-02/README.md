# Batched integer array initialization on tape

Ryzen 7 9700X on December 2, 2026. Both builds used Clang 23.1.4 Release, `BUSTER_HOST_ARCH=znver5` and `BUSTER_DEBUG_INFO=0`. The baseline was `5b29d9efe983af16dbaa6730c874aca13ba6e434`. The candidate was `2720fe52d1841f0b9fb3d64b2fae964cf5c3747f`. [Compiler PR #4025](https://github.com/buster14a/buster/pull/4025)

| Input | Baseline median | Candidate median | Wall time change | User cycles change |
|---|---:|---:|---:|---:|
| [utf8proc 2.10.0](utf8proc.log) | 3.647 ms | 3.341 ms | -8.39% | -9.46% |
| [musl iconv table fixture](iconv-tables.log) | 0.777 ms | 0.491 ms | -36.84% | -53.75% |
| [SQLite amalgamation](sqlite.log) | 12.757 ms | 12.717 ms | -0.31% | -0.33% |

Each workload ran under the exclusive host lock on CPU 2. Buster’s `time-runs` interleaved three executable copies per build, with two warm-up rounds and eighteen measured rounds. Each median covers 54 complete compiler invocations per build. Every input produced a tape object that matched the baseline byte-for-byte. The logs include complete commands, individual timings and hardware counters. The frozen corpus was `preprocessor-391e729af658`.

The utf8proc workload compiles the complete translation unit and the Unicode data it includes. [utf8proc source](https://github.com/JuliaStrings/utf8proc/blob/a1b99daa2a3393884220264c927a48ba1251a9c6/utf8proc.c)

The musl fixture extracts the seven unsigned-short table declarations from the frozen corpus, with their original dimensions and data headers. A small function reads from each table. The full `iconv.c` takes the compiler’s fallback path. To reproduce the timed fixture, point `musl` at the corpus’s `libc/musl` and compile with `-I "$musl/src/locale"`.

```sh
sed -n '/^static const unsigned short legacy_chars/,/^static int fuzzycmp/{ /^static int fuzzycmp/d; p; }' "$musl/src/locale/iconv.c" > iconv-tables.c
cat >> iconv-tables.c <<'EOF'
unsigned lookup(unsigned n) {
    return legacy_chars[n] + jis0208[0][n] + gb18030[0][n] + big5[0][n] + hkscs[n] + ksc[0][n] + rev_jis[n];
}
EOF
```

The SQLite workload compiles the full frozen amalgamation with the compile-count job’s feature flags.
