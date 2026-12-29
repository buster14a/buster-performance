# Wavefront Opt: chained constant-offset addressing and two-load rotations (buster#6958, PR #6971)

9700X `wf_bench --sweep` gate for `buster-opt -O2` (`5dcc868f90b8` over merge base `556844189f71`, manifest `418801df8e3dddd0`). `buster-cc` does not compile any modified file (`b1.c`, `b1_inline.c`, `b2_soa.c`, `b2_verify.c`).

## 9700X Compile-Time Gate (`buster-opt -O2`)

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9988 (15 rounds) | 1.0010 (15 rounds) | 1.0036 (15 rounds) | 0.9971 (15 rounds) | 1.0032 (17 rounds) | 1.0000 (15 rounds) | 1.0076 | 1.0032 (15 rounds) | **1.0018** | 1.0076 | 0.9996 | 0.85% |
| shell | 1.0000 (15 rounds) | 1.0008 (15 rounds) | 1.0036 (17 rounds) | 1.0005 (15 rounds) | 1.0004 (19 rounds) | 1.0011 (17 rounds) | 1.0045 (17 rounds) | 1.0037 (17 rounds) | **1.0018** | 1.0045 | 1.0002 | 0.63% |
| lua33 | 0.9978 (15 rounds) | 0.9996 (15 rounds) | 1.0052 (19 rounds) | 1.0034 (15 rounds) | 1.0013 (15 rounds) | 1.0028 (15 rounds) | 1.0029 (15 rounds) | 1.0075 | **1.0026** | 1.0075 | 1.0000 | 0.56% |
| raddbg | 0.9895 (15 rounds) | 0.9980 (15 rounds) | 0.9928 (15 rounds) | 0.9922 (19 rounds) | 0.9944 (15 rounds) | 0.9931 (15 rounds) | 0.9968 (15 rounds) | 0.9944 (15 rounds) | **0.9939** | 0.9980 | 0.9989 | 1.19% |

**Verdict:** Within the 1% gate — slowest placement reads **1.0076** (`sqlite3` at `p3168`); `raddbg` is **0.61% faster** on mean (**0.9939**, slowest **0.9980**). Full receipt: `sweep/buster-opt/report.txt`, raw samples in `sweep/buster-opt/raw/`.

## Generated Code (mbedTLS 2.28.9, `-U__GNUC__`, `--opt-verify`, 96/96 files)

- `census.py`: constant-index memory operands `1,393 -> 0`, total instructions `153,172 -> 148,983` (-2.7%), repeated loads `469 (5.4%) -> 213 (2.6%)`.
- `rot2.py`: missed two-load rotations `756 -> 0` (`20 -> 818` `ror`/`rol`; `sha256.o`: `0 -> 128` `ror`/`rol`, `128` `rorx` under `-march=znver5`).
- 16 MB SHA-256 Callgrind instruction count (identical digest `a8a60089…`): `2,661,201,738` (`main` `372d01a1`) -> **`1,651,943,458`** (-37.9% vs `main`, -15.4% below `gcc -O0`'s `1,951,575,309`; `gcc -O2` is `1,111,399,293`).
