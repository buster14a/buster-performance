# Direct calls' arguments and `_Generic`'s other associations: the time of buster#7173 (2026-12-31)

**`ddaa91ace`, which landed, over `main`'s `3c12730f1`:** `sweep-cc/` 0.9990 to 1.0059 on average, slowest 1.0078; `sweep-opt/` 0.9988 to 1.0044, slowest 1.0078; `sweep-cxx/` 1.0009, slowest 1.0049. `identity/` is of this pair.

**The head before**, whose tables follow (`efef69750-cc/`, `-opt/`, `-cxx/`):

`wf_bench --sweep` on the 9700X, `efef69750` over `main`'s `5b305c1e2`, eight placements. All within the 1% gate. `main` has had buster#6789 since, three lines of the preprocessor.

## `buster-cc`, all eight corpora, slowest placement 1.0085

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0057 | 1.0047 | 1.0073 | 1.0077 | 1.0038 | 1.0058 | 1.0049 | 1.0023 | **1.0053** | 1.0077 | 1.0011 | 1.29% |
| shell | 1.0077 | 1.0043 | 1.0045 | 0.9995 | 1.0031 | 1.0049 | 1.0082 | 1.0010 | **1.0042** | 1.0082 | 1.0037 | 1.37% |
| lua33 | 1.0073 | 1.0065 | 1.0045 | 0.9968 | 1.0001 | 1.0049 | 1.0050 | 0.9968 | **1.0027** | 1.0073 | 1.0016 | 2.48% |
| musl1336 | 1.0028 | 1.0043 | 1.0050 | 1.0012 | 0.9998 | 1.0053 | 1.0085 | 1.0022 | **1.0037** | 1.0085 | 1.0009 | 1.05% |
| ctest220 | 1.0040 | 1.0034 | 1.0026 | 1.0005 | 0.9987 | 1.0014 | 1.0027 | 1.0015 | **1.0019** | 1.0040 | 1.0097 | 1.72% |
| raddbg | 1.0039 (first 1.0100) | 1.0015 | 1.0052 | 1.0025 | 1.0048 | 1.0060 | 1.0025 | 1.0006 | **1.0034** | 1.0060 | 1.0006 | 0.37% |
| radbin | 1.0052 | 1.0036 | 1.0046 | 1.0023 | 1.0047 | 1.0016 | 1.0025 | 1.0014 | **1.0032** | 1.0052 | 0.9999 | 0.48% |
| lnk | 1.0022 | 1.0046 | 1.0076 | 1.0031 | 1.0031 | 1.0040 | 1.0078 | 1.0025 | **1.0043** | 1.0078 | 0.9999 | 0.74% |

## `buster-opt`, all eight corpora, slowest 1.0069

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0012 | 0.9974 | 0.9957 | 0.9966 | 0.9992 | 0.9976 | 0.9979 | 0.9957 | **0.9977** | 1.0012 | 0.9990 | 0.65% |
| shell | 1.0034 | 0.9999 | 1.0045 | 1.0015 | 1.0021 | 1.0003 | 1.0034 | 0.9994 | **1.0018** | 1.0045 | 0.9999 | 0.95% |
| lua33 | 1.0007 | 0.9961 | 1.0028 | 0.9964 | 1.0027 | 0.9988 | 1.0049 | 0.9966 | **0.9999** | 1.0049 | 1.0009 | 0.67% |
| musl1336 | 1.0052 | 1.0005 | 0.9951 | 0.9987 | 1.0058 | 1.0010 | 1.0069 | 0.9933 | **1.0008** | 1.0069 | 1.0010 | 1.32% |
| ctest220 | 1.0034 | 0.9980 | 1.0008 | 0.9996 | 1.0013 | 1.0023 | 1.0032 | 0.9973 | **1.0007** | 1.0034 | 1.0012 | 0.64% |
| raddbg | 0.9974 | 1.0025 | 0.9984 | 0.9978 | 0.9998 | 1.0035 | 1.0004 | 0.9960 | **0.9995** | 1.0035 | 1.0009 | 0.77% |
| radbin | 0.9970 | 1.0026 | 0.9975 | 0.9990 | 0.9996 | 1.0037 | 0.9967 | 0.9969 | **0.9991** | 1.0037 | 1.0003 | 0.72% |
| lnk | 0.9987 | 1.0019 | 0.9995 | 0.9961 | 1.0000 | 1.0024 | 0.9960 | 0.9967 | **0.9989** | 1.0024 | 0.9999 | 0.71% |

## `buster-cxx`, slowest 1.0040

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| headers | 1.0006 | 1.0040 | 0.9967 | 0.9976 | 0.9976 | 0.9962 | 0.9988 | 0.9948 | **0.9983** | 1.0040 | 1.0030 | 2.08% |

Samples, manifests and logs are in the directories. `identity/` has the SHA-256 of the drivers, of the corpora's inputs and of each object from both revisions: `runtime-objects.tsv` for the 36 files of
the runtime programs (`sqlite3.c`, `speedtest1.c`, `radbin`, Lua's 33), `all-objects.sha256` for all 3,188 of the corpora from both drivers. They are the same.

**Generators**, against clang 23, with the drivers' directory below `$S`:

- `ptrmat.py DRIVERS`: every pair of 32 pointer types in 11 contexts, 11,264 units. None differs; 3,748 do on `main`, 28 of them outside of calls.
- `strsel.py DRIVERS SEED N`: initializers with nested `_Generic` and `__builtin_choose_expr` whose parts declare enumerators that others name, compared by their bytes. None of 6,000 differs; 60 of 3,000 do on `main`.
- `callfuzz.py`: direct calls, parameter types x arguments x positions x kinds of functions. 2 or 3 of 3,000 differ, all with a transparent union whose member lacks a qualifier.
- `genfuzz2.py`: faults in any association of a selection. `stepfuzz.py`: doubtful zeros around loops. None differs.
