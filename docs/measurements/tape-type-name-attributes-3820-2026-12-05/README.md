# #3820: a type name's attribute check across windows (2026-12-05)

[buster#4242](https://github.com/buster14a/buster/pull/4242) fixes a window dependence in one of
[buster#3820](https://github.com/buster14a/buster/issues/3820)'s strictness checks.

`tape_cc_type_name` used to leave a unit with an attribute a type doesn't take in a type name (clang's
`-Wignored-attributes`) by reading the type name's tokens again from its start, a token index into the window. A window
that ended inside the type name moved its tokens and made that index stale.

The fix marks such an attribute as its name is read (`BUSTER_TAPE_ATTR_DECLARATION`). This record holds the
reproduction, the checks on the fix and the comparisons for units it doesn't touch, all on the Ryzen 7 9700X
(`benchpress`). The trees were built with `./build.sh --config Release` and its pinned clang, and each step ran under
`exclusive.sh`.

## Trees

- `base`: buster `b85dfba818a07639c5e3d9d56be55c044d50df52`, the head of
  [buster#4187](https://github.com/buster14a/buster/pull/4187), where the fix starts.
- `work`: `base` with the fix, buster `0ef9c876816401fe1f69ab74aa16088b95a8b20e`; it is `fix.patch` on the 9700X,
  byte for byte the PR's diff.
- `scripts/test-only.patch`: the strengthened `test-tape` alone, applied to `base`, for the old behaviour planted back.

## Scripts

`scripts/common.sh` names the paths, the lock and `sqlite3.c`'s flags.

- `sqlite3.c` comes from the frozen corpus `preprocessor-391e729af658`.
- The RAD Debugger's units are compiled by the bundle `raddebugger-tape-5b0d5f6` (its `compile.sh`), from
  [tape-rad-9700x-2026-12-01](../tape-rad-9700x-2026-12-01/README.md).

| Script | What it does |
|---|---|
| `tree.sh`, `work.sh` | build the trees |
| `testtape.sh` | runs `test-tape` |
| `probe.sh`, `probe-all.sh` | compile a construct after 0 to 600 empty statements, so that a small unit's 512-token window ends at every place in it, and record the path's answer (`results/probe/*.tsv`: shift, exit status, the object's writer, the reason) |
| `params.sh` | runs ten cases of attributes on parameters and in type names, without `-w` (`results/params/`) |
| `compare.sh` | compiles each unit by both trees back to back and compares the objects |
| `count.sh` | counts user instructions, alternating trees, pinned to CPU 2 |
| `verify.sh` | the comparison, the counts, the parameter cases, `check-call-graph` and a planted fault, in that order |

`verify.sh`'s planted step failed: the build stopped in the linker with a bus error, while `/tmp` on the 9700X was 88%
full. Its restore step also named the patch's path wrongly. So `stop.sh` ended it before its `test-tape` ran on the
fix's binary. `planted.sh` ran the planted step again, testing only after a successful build, and restored the fix
(`results/planted.log`; the restore's rebuild is housekeeping and not recorded). `guard.sh` was the first attempt at
that restore and never ran past its wait.

## Results

### Reproduction

At windows of one token, three loud refusals were written by the old generator, on one thread and piped
(`results/test-tape-repro.log`, the reproduction; `results/old-generator.log`, the old generator with the new test):
- `noinline in a cast's type name`;
- `aligned among a sizeof's type name's specifiers`;
- `an alignment after a pointer in sizeof's type name`.

At the path's own windows, both new units, whose type names are longer than a window, were written too.

### Probes at real windows

The probes ran on the old generator (`results/probe/`, `results/probe-base*.log`):

| Construct | Written with no diagnostic | Left |
|---|---|---|
| `decl`: `((long (__attribute__((noinline)) *)(long))p)(x)` | 12 of 601 shifts (520–531) | the rest |
| `star`: `sizeof(long (* __attribute__((aligned(8))))(long))` | 7 (550–556) | the rest |
| `spec`: `sizeof(__attribute__((aligned(16))) long)` | none | all 601 |
| `cast`: `((__attribute__((noinline)) long (*)(void))p)()` | none | all 601 |
| `comma`, `dots`: the parameter list's lookbacks, under `-w` | none | all 601 |
| `main` after a padded function, under `-w` | written at all 601, as it should be | none |

### The fix and the planted faults

- **The fix:** `test-tape` passes (`results/fix.log`, `results/test-tape-fix.log`). 162 programs ran at 4 window sizes,
  457 units were refused, and every object and refusal was the same piped.
- **The old generator with the new test:** `test-tape` fails (`results/old-generator.log`,
  `results/test-tape-old-generator.log`).
- **The fix with the switch's `default` unmarked:** `test-tape` exits 1 (`results/planted.log`,
  `results/test-tape-planted.log`). Six refusals answer 0 on one thread at the path's own windows.
- **`./build.sh check-call-graph --config Release`** passes (`results/call-graph.log`): 45 translation units, 0
  cycles, 5 allowed.

### Parameter cases

`results/params/` holds the cases, without `-w`. All ten answer the same before and after but `p4`: `may_alias` on the
pointer and `noinline` on the parameter, which the old rescan reached and the fix doesn't. `d1` and `p1` (`noinline` on
a parameter, with no list on the declarator) were written before and after; clang warns there.

### Units the fix doesn't touch

`results/verify.log`, `== compare` and `results/count.txt`.

**Objects:** `sqlite3.c`, the RAD Debugger's five units and `assets`, with and without `-g`, are the same byte for byte:
14 objects, 0 different.

**User instructions**, median of 5 alternating rounds. The RAD units are counted through `compile.sh`:

| Unit | `base` | `work` | Change |
|---|---:|---:|---:|
| `sqlite3.c` | 165,788,125 | 165,784,970 | −0.002% |
| `metagen` | 145,466,251 | 145,480,615 | +0.010% |
| `raddbg_server` | 160,861,932 | 160,872,618 | +0.007% |
| `radbin` | 249,032,445 | 249,021,068 | −0.005% |
| `radlink` | 286,567,723 | 286,554,282 | −0.005% |
| `raddbg` | 976,515,313 | 976,464,630 | −0.005% |
