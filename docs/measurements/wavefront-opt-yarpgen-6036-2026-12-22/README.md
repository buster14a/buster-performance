# YARPGen's programs through wf_opt_diff (buster#6036, part 2)

2026-12-22, a cloud container with 4 CPUs. Correctness only, no timing claims.

| Seeds 1 to 1400 | Programs |
| --- | ---: |
| Compared: clang -O0 and -O2 agree | 1,123 |
| Left out: clang -O2 can't link the program, its data passes the small code model | 277 |

| Compiler | Right | Wrong | Refused | Malformed |
| --- | ---: | ---: | ---: | ---: |
| `buster-wf-cc` (O0) | 1,097 | 0 | 26 | 0 |
| `buster-wf-opt -O1` | 1,097 | 0 | 26 | 0 |
| `buster-wf-opt -O2` | 1,097 | 0 | 26 | 0 |
| `buster-wf-opt -O3` | 1,097 | 0 | 26 | 0 |

The same 26 programs are refused at every level: 22 have a function with more than 64 parameters (buster#5607) and 4 an object of
2 GiB or more (buster#5311, a documented limit).

- **Known failures:** the run had the list of buster `5def9c3`, with 19 seeds. It reports 76 known failures, 28 new ones (the four
  levels of 7 more seeds) and 0 listed that didn't happen. The 7 are listed in `d751105017b32376a64799dd74ee1ac26cf104a1`. The 26 listed seeds were then run again
  one by one with their lines: 0 new and 0 stale each (`results/listed-seeds-rechecked.txt`). The whole range wasn't run again with
  the longer list.
- **An earlier run**, with Csmith's limit of 1 second, compared 1,101 and left out 22 more as too slow, some or not by the machine's
  load. At 5 seconds none is left out for time.
- **Left out:** `results/left-out.txt` has each seed with clang's message, always "relocation truncated".
- **Generator:** `intel/yarpgen` at `1adb290f453505838f3aa33dc571f292b0c1810f`, built with g++ 13.3 (`-DCMAKE_BUILD_TYPE=Release`),
  run with `--std=c --out-dir=. --check-algo=hash --seed=N`.
- **Compilers:** both drivers from main's `f28430d` sources, which the branch doesn't change, built with clang 23.1.8 at `-O3` for `vector`.
  `--opt-strict`, `--opt-verify` and `--objcheck` are on.
- **Not covered:** each program is one unit, so calls between separately compiled files aren't.

SHA-256: yarpgen `b8061e90e71b12614d2161261eaf0924866f0fe6fdf662acbb18c3db33891dfd`,
buster-wf-opt `5019f7ac6adca4555f067375ba6c407252cf7e173dcc176081dcee7857c78c18`,
buster-wf-cc `d91c6c0b5389c94ddc22845d0ec9b4481e82c3e1a81fc44eddc75e97d31cc59e`.

The run, from buster's root:

```sh
build/wf_opt_diff yarpgen --seeds 1..1400 --known tests/wavefront/opt_exec/yarpgen_known.tsv --yarpgen build/yarpgen-gcc/yarpgen \
    --wf-cc build/buster-wf-cc --wf-opt build/buster-wf-opt --objcheck build/wf_objcheck
```
