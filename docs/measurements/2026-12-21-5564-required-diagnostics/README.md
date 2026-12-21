# Required diagnostics (#5564): cost on the 9700X

[buster#5564](https://github.com/buster14a/buster/issues/5564): the wavefront engine now fails the compile on failed
static assertions, undeclared identifiers and functions, missing members, misplaced `break`/`continue`, undefined and
duplicate labels, duplicate `case` values, invalid directives, unclosed brackets, unknown file-scope type names and
`return` value mismatches, and fixes two miscompiles the checks exposed (a parenthesized object declarator skipped to
its `;`, and a member named like a typedef dropped from its struct).

## Builds

- base: buster `6141fb5` (main when the work started); head: the branch's `44cc3a0`, the same tree as the PR head
  but for `main`'s later merges. Variants for the bisect are listed below; every binary's SHA-256 is in
  `binaries.sha256`.
- Built in a cloud container with CI's LLVM 23.1.4 (`/root/.cache/buster/toolchain/4444af0bee44de2d`):
  `clang -O3 -march=znver5 -fno-strict-aliasing -static -Wl,--wrap=__register_frame_info
  -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c`. The placement builds compile
  `wf_cc.c` to an object and link `tools/wavefront/wf_pad.c` (`-DWF_PAD_BYTES=0/16/32/48`) first.
- Inputs: the frozen `sqlite3.c` of `tools/ci/fetch-wavefront.sh` (`-Iin in/sqlite3.c`) and Lua 5.4.8's `src`, copied
  into the record's run directory on benchpress; objects to `/dev/shm`. Base and head objects are byte-identical on
  every input timed here.

## User instructions (`perf stat -e instructions:u -r 3..10`, CPU 2, `benchpress/inst*.sh`)

| unit | base | head before the rework (`fb81a47`) | head (`44cc3a0`) |
| --- | ---: | ---: | ---: |
| sqlite3.c | 105,201,141 | 105,727,773 (+0.50%) | 105,433,469 (+0.22%) |
| lvm.c | 20,268,895 | 20,354,317 (+0.42%) | 20,339,552 (+0.35%) |
| lparser.c | 6,416,460 | 6,447,808 (+0.49%) | 6,435,731 (+0.30%) |
| lstrlib.c | 8,159,824 | 8,185,285 (+0.31%) | 8,174,517 (+0.18%) |
| lcode.c | 9,504,986 | 9,544,162 (+0.41%) | 9,530,101 (+0.27%) |

Bisect of `fb81a47` (instructions:u, sqlite3.c / lvm.c): the first commit `fe3ce66` +174,680 / +80,615; the O(n²)
duplicate-case check +333,116 / +3,890 (`nosw` removes it); the directive change ~0 (`nolex`); the undeclared-name
checks ~0 (`c1u`); the typedef-member flag +110,188 / +24,364 (`c1i`). `44cc3a0` makes the case check linear for
rising and dense switches and turns the flag into a look-back made only after a typedef name. Removing, one at a
time, the parenthesized-declarator path (`vA`), the member check (`vB`), the member-scope static assertion test
(`vC`) and the label, return and end-of-unit checks (`vD`) each moved lvm.c by under 1,500 instructions; the rest of
lvm.c's +0.35% was not attributed (per-symbol samples at this scale were noise).

## Wall time (`wf_bench --pair --repeat 2 --reps 25`, CPU 2, ratio head/base after itself)

| unit | p0 | p16 | p32 | p48 |
| --- | ---: | ---: | ---: | ---: |
| sqlite3.c | 1.0009 | 1.0012 | 0.9994 | 1.0028 |
| lvm.c | 1.0047 | 1.0054 | 0.9987 | 1.0049 |

`benchpress/pl.sh PAD ARGS...` ran each cell under `exclusive.sh`. Medians (ms, after itself): sqlite3.c base 8.988 to
9.021, lvm.c 1.684 to 1.702.

Single-link pairs, kept for the placement lesson: `fb81a47` read 1.0007 on sqlite3.c (`raw-sqlite.txt`), and `44cc3a0`
linked in one step read 1.0307 on sqlite3.c, 1.0161 on lvm.c and 1.0130 on lparser.c (`raw-*-h2.txt`) with fewer
instructions than `fb81a47`: its warm `.text` functions (`wf_handle_directive`, `wf_warp_inactive_if`) moved by 16
bytes. The four placements above put that link at the high end of a 0.999 to 1.005 spread.

## Objects

`cmpall.sh` compiles SQLite (`sqlite3.c`, `shell.c`), Lua's 33 units, musl's 1,524 sources (1,397 compile under
both), the RAD Debugger's `raddbg_main.c` and c-testsuite's 220 units with main and with the branch: 1,781 units,
objects identical but `shell.c` and c-testsuite `00129.c`, the two fixed miscompiles; no unit changed exit status.
`wf_gates --arch native` passed all nine gates in the container on the merged branch.
