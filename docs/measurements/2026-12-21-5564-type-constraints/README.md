# Required diagnostics, step 4 (#5564): cost on the 9700X

Step 4 of [buster#5564](https://github.com/buster14a/buster/issues/5564): invalid binary operands, `*` and calls of
non-pointers, `&` of a bit-field, struct/void/floating-pointer conversions, argument counts against prototypes, a
missing `;` after an expression, incomplete locals and `sizeof` of incomplete types; plus the nested abstract
declarators of [buster#5794](https://github.com/buster14a/buster/issues/5794).

Base: buster `a28c42e` (main). Head: the branch's `1dd0bf8`. Both built with CI's LLVM 23.1.4,
`clang -O3 -march=znver5 -fno-strict-aliasing -Isrc -c tools/wavefront/wf_cc.c`, linked static with
`tools/wavefront/wf_pad.c` (`-DWF_PAD_BYTES=0/16/32/48`) first. `cc-head2-p0` is the head; `cc-head-p*` at the four
pads were relinked from the same object; `cc-nodc-p0` is the head without the inlined direct-call argument count
check. SHA-256 in `binaries.sha256`. Inputs: the frozen `sqlite3.c` (compiled without `-DSQLITE_OMIT_LOAD_EXTENSION`,
so its object differs: `unixDlSym` now lowers, #5794) and Lua 5.4.8's units (objects identical).

## instructions:u (`inst.sh`, `perf stat -r 10`, CPU 2)

| unit | base | head (before the cast pre-test) | head | head without the direct-call count check |
| --- | ---: | ---: | ---: | ---: |
| sqlite3.c | 106,383,417 | 106,686,707 | 106,654,197 (+0.25%) | 106,508,364 |
| lvm.c | 20,534,741 | 20,561,144 | 20,546,471 (+0.06%) | 20,543,076 |
| lparser.c | 6,589,209 | 6,599,131 | 6,599,080 (+0.15%) | 6,593,268 |
| lstrlib.c | 8,248,875 | 8,257,542 | 8,256,455 (+0.09%) | 8,252,688 |
| lcode.c | 9,718,357 | 9,725,703 | 9,724,712 (+0.06%) | 9,721,012 |

## Wall time (`pl.sh PAD`, `wf_bench --pair --repeat 2 --reps 25`, head/base after itself)

| unit | p0 | p16 | p32 | p48 |
| --- | ---: | ---: | ---: | ---: |
| sqlite3.c | 1.0014 | 0.9991 | 0.9958 | 1.0018 |
| lvm.c | 1.0020 | 1.0053 | 0.9935 | 0.9985 |

## Objects

The branch's `buster-wf-cc` against main's on SQLite (`sqlite3.c` and `shell.c` with `-DSQLITE_OMIT_LOAD_EXTENSION`),
Lua's 33 units, musl's 1,524 sources (1,397 compile), the RAD Debugger's `raddbg_main.c` and c-testsuite's 220: 1,781
units, every object identical, no exit status changed. `wf_gates --arch native` passed all nine gates in the container
on the merged branch.
