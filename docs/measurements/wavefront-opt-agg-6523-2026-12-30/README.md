# Wavefront Opt: trim `.wf_opt_agg` cold helpers (#6523)

Qualification record for [buster14a/buster#6988](https://github.com/buster14a/buster/pull/6988) (issue [#6523](https://github.com/buster14a/buster/issues/6523), follow-up to [#6315](https://github.com/buster14a/buster/issues/6315)).

## Revisions and build

- **Base:** `3204fc704949d3aaa0a97cb3308b725bf3982b03` (tree `d45449c519d7ca03d6be34e901143c5157c9ea55`)
- **Head:** `be46e0364a0631659f66fdc4c4f22c0265e9ce8f` (tree `8c2642f2b4a8b26b2e4123d4c22af354e798c03b`)
- **Toolchain:** `clang version 23.1.4` (`c336d48383874cff`) for sweep and `same-code` builds (`znver5`); `clang version 23.1.1` (`939a882527432ec2`) on `benchpress` for the `wf_gates --only objcheck` host harness
- **Hardware:** AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, under `exclusive.sh` / `.wf-turns`)

## 9700X `buster-opt -O2` sweep (`78b883bdc3deb765`)

Full 8-corpus `wf_bench --sweep` (`sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk`), 8 placements, 4 fresh copies per build, after-itself medians (`main, head, head, main`), 25 rounds unless early-stopped below 1.0075. All 64/64 cells passed with 0 retests; `wf_bench --sweep report` exited `0` (slowest placement **1.0071**, within the 1% gate).

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0013 (17) | 0.9985 (15) | 1.0012 (17) | 1.0001 (15) | 0.9992 (23) | 0.9993 (17) | 1.0008 (19) | 1.0023 (17) | **1.0003** | 1.0023 | 1.0005 | 1.39% |
| shell | 1.0000 (15) | 1.0017 (15) | 1.0001 (15) | 1.0032 (17) | 1.0002 (15) | 0.9970 (17) | 1.0053 (21) | 1.0031 (17) | **1.0013** | 1.0053 | 0.9995 | 0.97% |
| lua33 | 1.0028 (15) | 0.9982 (15) | 0.9981 (19) | 1.0000 (15) | 1.0026 (15) | 0.9978 (15) | 1.0020 (15) | 0.9978 (15) | **0.9999** | 1.0028 | 0.9996 | 0.56% |
| musl1336 | 1.0071 | 0.9974 (17) | 0.9991 (19) | 0.9928 (17) | 1.0069 | 0.9982 (17) | 0.9991 (19) | 1.0013 (17) | **1.0002** | 1.0071 | 1.0011 | 1.42% |
| ctest220 | 0.9998 (19) | 0.9998 (19) | 1.0017 (21) | 0.9999 (21) | 1.0009 (19) | 0.9978 (19) | 0.9989 (19) | 1.0021 (21) | **1.0001** | 1.0021 | 1.0020 | 0.74% |
| raddbg | 0.9880 (15) | 0.9891 (21) | 0.9902 (15) | 0.9933 (19) | 0.9921 (15) | 0.9935 (15) | 0.9906 (15) | 0.9925 (17) | **0.9912** | 0.9935 | 1.0002 | 0.79% |
| radbin | 0.9973 (15) | 0.9958 (21) | 0.9970 (15) | 1.0014 (17) | 0.9986 (15) | 1.0003 (19) | 0.9978 (17) | 0.9982 (21) | **0.9983** | 1.0014 | 0.9996 | 0.61% |
| lnk | 0.9998 (15) | 0.9918 (17) | 0.9980 (15) | 1.0006 (19) | 0.9954 (15) | 0.9968 (17) | 1.0000 (15) | 0.9995 (15) | **0.9977** | 1.0006 | 1.0000 | 1.04% |

## Supporting receipts

- **`buster-cc` unchanged ([same-code-buster-cc.txt](same-code-buster-cc.txt)):** `same-code revisions --strict --file` confirms `buster-cc` is byte-identical (`7825eb00587003be`, 2,049 functions, 3,296 linked functions, 0 moved hot functions), so no `buster-cc` sweep is needed.
- **Timed ELF section layout ([timed-sections.txt](timed-sections.txt)):** In `base/p0` -> `head/p0`, `.wf_opt_agg` shrinks from `0x948f` (38,031 B) to `0x89f1` (35,313 B, `-2,718 B`), `.wf_opt_promo_s` (`0x53bd`) and `.wf_opt_promo` (`0x15f4`) remain unchanged, and `.wf_opt_agg_cold` (`0xa70`, 2,672 B) sits behind `.wf_opt_promo`.
- **Same objects across all 8 corpora + value fixtures ([objects.txt](objects.txt)):** `wf_gates --only objcheck` on `benchpress` comparing the exact `znver5` base (`76e21d8acc73146a`) and head (`f522edc787a618d6`) `buster-opt` drivers verified **1,891/1,891 `-O0` and 1,891/1,891 `-O2` (3,782 total) byte-identical objects**, with negative controls and `#6014` `--opt-verify` passing (`9.58 s`).
- **`#5520` `runtime same-objects` ([runtime-same-objects.txt](runtime-same-objects.txt)):** `samerun.sh` comparing base (`a669952851bca5c0`) vs head (`13d94ed031b6ce83`) `v3` `buster-opt` (`-O2` and `-O2 --wf-opt`) verified **74/74 byte-identical objects** across `speedtest1.c` (SQLite 3.53.2, `b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675`), `sqlite3.c` (`-DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE`), all 34 Lua 5.4.8 units (`-DLUA_USE_POSIX`), and `radbin_main.c`.

## Files

- `report.txt`, `manifest`, `revisions`, `machine`, `run.log`, `raw/*.raw`: full `wf_bench --sweep` outputs (`78b883bdc3deb765`).
- `same-code-buster-cc.txt`: `same-code revisions --strict --file` output for `buster-cc`.
- `objects.txt`: two-revision `znver5` `wf_gates --only objcheck` output from `benchpress`.
- `runtime-same-objects.txt`: `samerun.sh` output for all `#5520` runtime-profile units.
- `timed-sections.txt`: `readelf -SW` executable sections for timed `base/p0` and `head/p0`.
