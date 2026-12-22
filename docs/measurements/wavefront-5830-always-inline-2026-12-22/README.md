# Wavefront: always_inline calls expanded where they stand (buster#5830), 2026-12-22

Ryzen 7 9700X (`benchpress`) under `exclusive.sh`, CPU 2. Head is buster#6085. Drivers were built in a cloud container with
clang 23.1.8 and the Zen 5 version's flags (`scripts/pb.sh`), then stripped.

**Result:** radbin runs about 3% faster with the same output and every RAD program's text shrinks, but **the final head misses the 1%
compile gate**: `lnk.c` 1.0116 (slowest placement 1.0185), radbin 1.0095 (1.0156). The same protocol had passed one merge earlier.

## Run time

radbin converting `raddbg_c0g` (the input of `optimization-families-wf-vs-clang-2026-12-21`), 9 interleaved rounds
(`scripts/rt1.sh`), median user cycles, three separate runs with builds of three trees:

| run | main | main, a second copy | head | head / main | head / second copy |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1, 96-token limit (`runtime-1.txt`) | 3,318.6 M | 3,331.2 M | 3,214.6 M | 0.9687 | 0.9650 |
| 2, final limits (`runtime-2.txt`) | 3,302.6 M | 3,333.3 M | 3,208.0 M | 0.9714 | 0.9624 |
| 3, final tree (`runtime-3.txt`) | 3,363.3 M | 3,318.5 M | 3,208.6 M | 0.9540 | 0.9669 |

Two copies of one binary differ by up to 1.3%, so read the gain as about 3%. Retired instructions fall by 1.6%. A first version,
which returned some values without a copy, read 0.9458; that was wrong code for `f(&v) + g(&v)`.

speedtest1 and Lua are the same executables from both compilers (`sizes.txt`), so there was nothing to time.

## Size

`.text`, head / main (`sizes.txt`): radbin 0.9866, lnk 0.9917, raddbg 0.9970, metagen 0.9475, raddbg_server 0.9651. The objects of
`sqlite3.c`, `shell.c`, `speedtest1.c`, Lua (33) and musl (1,464) are byte-identical.

## Census

`always_inline` functions in `radbin_main.c`: 4,104 defined (the intrinsics' headers), 64 called, at 619 of the unit's 6,686
direct call sites (`census-static-avx2.txt`). Executed calls, radbin on its own `-O0 -g` build (`census-executed.txt`,
counted with an `int3` at each function's entry, `scripts/trap.c`):

| body | calls | share |
| --- | ---: | ---: |
| one `return` expression | 1,589,906 | 88.0% |
| statements without a `return` | 142,602 | 7.9% |
| statements, then a `return` | 47,431 | 2.6% |
| a loop | 24,650 | 1.4% |
| an `if` | 2,171 | 0.1% |

- **Valgrind isn't a census for this program.** It hides AVX-512, so radbin's searches take their AVX2 path: 3.53 M calls,
  75.9% of them one expression (`census-static-avx2.txt`).
- **The earlier estimate, 15.3% of radbin's samples, was too high.** It counted every function that clang's build lacks, xxHash's
  helpers among them. xxHash drops `always_inline` when `__OPTIMIZE__` isn't defined, so for Wavefront they are ordinary
  functions. What is left after the change is mostly the bodies' own `-O0` code: `_mm512_set1_epi8` is 64 loads and 64 stores.

## Compile time

**Final head, which fails** (`compile-final-2.txt`): `46505fe43` against main `df17369f6`, with buster#6069 merged in and the same
protocol as the table below it.

| | mean | slowest placement | main's second pair / its first |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 1.0035 | 1.0064 | 1.0007 |
| `shell.c` | 1.0006 | 1.0037 | 1.0028 |
| Lua, 33 units | 1.0008 | 1.0062 | 1.0022 |
| musl, 1,336 units | 0.9996 | 1.0038 | 1.0000 |
| radbin | 1.0095 | 1.0156 | 0.9996 |
| lnk | 1.0116 | 1.0185 | 1.0006 |
| raddbg | 1.0052 | 1.0102 | 0.9995 |

The extra user instructions are the same in both runs (+0.8% radbin, +0.9% lnk), so placement probably decides the difference; that is
not proven. Read the cost as 0.6% to 1.2% on files full of intrinsics.

**The run one merge earlier, which passed:**

`wf_bench --pair`, eight placements, runs after itself, ratio to main. The gate is 1%.

| | mean | slowest placement | main's second pair / its first |
| --- | ---: | ---: | ---: |
| `sqlite3.c` | 1.0009 | 1.0081 | 1.0023 |
| `shell.c` | 0.9999 | 1.0031 | 1.0034 |
| Lua, 33 units | 0.9987 | 1.0039 | 1.0010 |
| musl, 1,336 units | 0.9995 | 1.0066 | 1.0007 |
| radbin | 1.0059 | 1.0083 | 1.0000 |
| lnk | 1.0067 | 1.0093 | 1.0007 |
| raddbg | 1.0033 | 1.0054 | 1.0010 |

This is `compile-final.txt`: head `e99f5e019` against main `bb2734571`, arms main, head, head, main with three fresh copies each
(`scripts/bal.sh`), the outer pair against the inner. The design was fixed before the run.

**The sweeps before it, which failed:**

| version | arms | radbin | lnk |
| --- | --- | ---: | ---: |
| 96 tokens, statements | main, head, main | 1.0214 | 1.0258 |
| 48 tokens, less copying | main, head, main | 1.0187 | 1.0222 |
| one statement, 32 tokens | main, head, main (`compile-main-head-main.txt`) | 1.0117 | 1.0130 |

The third is the version of both final runs. Main's own binary as the third arm of that run read 1.0028 and 1.0036: the first arm is
favoured by about 0.3%, which is why the final design has main on both sides. The rest of the difference, 0.3%, is unexplained; the
trees differ too (that pair had buster#6069 and not buster#6072).

**Where the time goes** (time-stamp counters): lowering a body again at each call. In the 96-token version 581 expansions in radbin
took 147 us and reading 64 functions 34 us; hiding names, binding and copying the body were 14 us together. So the fix was to expand
less. Tuning did little: a flat list in place of a hash table, no `cold` on the expansion's functions and no mapping of the state
each changed nothing measurable.

**What is left is intrinsics.** Of radbin's 360 expansions nearly all are one-line SSE and AVX functions (`_mm_cmpeq_epi8` 49 times,
`_mm_movemask_epi8` 45, `_mm256_movemask_epi8` 41).

**Size decided the limits first:** with 512 tokens a body and 16,384 a call, `lnk.c`'s text grew by 12.8%, two thirds of it 56 copies
of BLAKE3's `g`.

## Correctness runs

- `scripts/cs.py` with `ai_cs.py`: Csmith programs whose functions are all made `always_inline` and defined before their
  callers. In 60 of them 5,913 calls become 235.
- `scripts/lib_ai.sh` with `ai_ify.py`: the same for Lua 5.4.8, `sqlite3.c` and `shell.c`.
- They found that main loses `(*q)++`'s old value when `q` is in the frame (buster#6010's rule, fixed by buster#6070): a
  build of main that keeps every local in the frame gives the same wrong checksums for seeds 263 and 974 without expanding anything.

The scripts name the session's scratch directory.
