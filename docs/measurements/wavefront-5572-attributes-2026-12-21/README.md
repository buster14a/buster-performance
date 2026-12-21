# Wavefront #5572: attributes that change the object, 9700X gate

[buster#5777](https://github.com/buster14a/buster/pull/5777) makes `weak`, `visibility`, `constructor`/`destructor`,
`section`, `ifunc`, `cleanup` and `mode` attributes take effect in `buster-wf-cc`, or fail the compile
([buster#5572](https://github.com/buster14a/buster/issues/5572)). Measured on benchpress (Ryzen 7 9700X) under
`exclusive.sh`, CPU 2, Clang 23.1.4 (`toolchain.txt`), with the paired 1% gate protocol of earlier wavefront PRs
(`measure.sh`, `gate_check.py`): `wf_pad.o` placements 0/512/1024, orders aa/ab/ba, 49 paired rounds per cell,
self/other predecessor states. Base `b5086bc3e` (main), inputs SQLite 3.53 `sqlite3.c`
(`0a409f16...`) and `shell.c` (`b8af27d9...`).

## gate1: head `52fe27155`, held

`wf_attr_is`, `strlen` and `memcmp` took 8.5% of the instruction samples: glibc's headers put several advisory
attributes on every declaration, and the first item parser compared each against every known name.

| corpus | A/A 95% interval | A/B and B/A 95% interval |
| --- | --- | --- |
| `sqlite3` | [-0.146%, +0.393%] | [+1.531%, +1.976%] |
| `shell` | [-0.235%, +0.257%] | [+1.768%, +2.807%] |

`stages/perfstat-*`: instructions 105.24 M to 108.82 M (`sqlite3`), 36.78 M to 38.37 M (`shell`).

## Bisection by stage (`stages/`)

`buster-wf --perf-stages 5` on `sqlite3.c`, binaries built in the cloud container with clang 23.1.8 (`var.sh`), so
only differences between rows mean anything. Instructions, millions:

| build | FILE_SCOPE | FUNC_BODY | ELF_WRITE | total |
| --- | --- | --- | --- | --- |
| v0 base | 6.833 | 49.603 | 0.796 | 105.599 |
| v1 head with the length-switch classifier, items walked one by one | 7.292 | 49.682 | 0.825 | 106.166 |
| v2 v1 with the base's attribute parser | 6.890 | 49.679 | 0.787 | 105.723 |
| v3 v1 without the declarator hook | 7.238 | 49.681 | 0.787 | 106.072 |
| v4 one-pass walk, raw-spelling classifier with a byte guard | 7.004 | 49.680 | 0.825 | 105.876 |
| v5 v4, hook always inlined, two resets a declaration | 6.982 | 49.680 | 0.825 | 105.853 |

FUNC_BODY's +0.08 M is the test of `cleanup_count` at each closing brace and `return`.

## gate2: head `a3448a81c` (v5's source), passes

| corpus | A/A 95% interval | A/B and B/A 95% interval |
| --- | --- | --- |
| `sqlite3` | [-0.137%, +0.244%] | [-0.134%, +0.218%] |
| `shell` | [-0.150%, +0.174%] | [-0.222%, +0.570%] |

18/18 outcomes returned 0 and `gate_check.py` exited 0. The worst cell is `shell` at placement 512
(+0.393% ab, +0.464% ba); the other placements read -0.09% to +0.10%.
