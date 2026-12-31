# C file names, include depth and timestamps

**Superseded by the merge of #6831.** These measurements describe 4fca25d99 only. They are retained for the history of the PR.

[PR 6851](https://github.com/buster14a/buster/pull/6851) changes the shared preprocessor. The comparison uses the [reviewed head](https://github.com/buster14a/buster/commit/4fca25d990b1917047751cd6ca9afb496d800f44) and its [merge base](https://github.com/buster14a/buster/commit/5314f69e880d337dabe4587f6babb21209ba233b). The benchmark and input fetcher come from [f76995792](https://github.com/buster14a/buster/commit/f76995792952c7bd3fd0cc9cb8de23e4b2696b4f). Each pair used its own driver and host flags from the two revisions. Clang 23.1.4 built buster-cc and buster-cxx. For buster-opt, Clang 22.1.8 gave all ten tracked symbols eight distinct placements after the pinned compiler produced collisions. The optimizer timings apply to that build. See [build notes](build-notes.md) for all attempts.

## Coverage

The queue's path check found nine files in the three compiler drivers and 809 changed driver lines. It selected the five preprocessor workloads for each C driver and the headers workload for C++. The C++ entry point now delegates to the new shared evaluator. The file layout and build rules are unchanged. Each driver directory holds the placement check, manifest, machine name, samples and report. The reports include the input and program hashes. Each sweep ran on Benchpress under the shared lock.

## Generated code

The [object comparison](same-objects.txt) for the timed builds covers SQLite 3.53.2's speedtest1, sqlite3.c, the 34 Lua source files and radbin at -O2 with and without --wf-opt. Each pair compiled successfully and matched byte for byte. [Clang 23.1.4 and LLD builds](same-objects-23.txt) also matched in all 74 cases with the same object hashes. The comparison uses [samerun.sh](https://github.com/buster14a/buster-performance/blob/1dcd4c621c049d28a9fc24dcae2cd752b36074e8/docs/measurements/wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh) on the two p0 optimizing drivers. Both commands use the same Clang 23 resource headers, Debian x86-64 system headers and FreeType 2.13.3 headers. The SHA-256 of speedtest1.c is b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675.

## Integration checks

A separate local merge of the reviewed head into f76995792952c7bd3fd0cc9cb8de23e4b2696b4f produced tree 5b34054ab6aec6eef57451b5001a81613bab3a69. Its vector builds passed buster-wf --test and the driver and values fixtures. These include the file-context tests and the six-unit __VERSION__ header reuse test. Clang 23's resource headers were mounted at /usr/lib/clang/23/include for the fixtures.

The [base module check](base-area.txt) passed. The unrestricted checker reported [nine findings](integration-modules.txt), identical to the [nine on main](main-modules.txt). Neither reports the lazy accessor from [#6818](https://github.com/buster14a/buster/issues/6818). The two checks counted 21,954 and 21,945 uses respectively.

Rebuilding predefs.h from the unbaked seeds on the PR head reproduced the committed file byte for byte. On the local merge, all 402 names and 269 macro definitions still match. Only 31 source offsets in wf_baked_pp_tok_data shifted by 2,112 bytes, for eight left parentheses, eight right parentheses, ten minus signs and five token-pasting operators. The token kinds and macro definition hashes are unchanged.

## Results for 4fca25d99

All 88 cells stayed within the 1% limit. The largest elapsed-time ratios were 1.0073 for [buster-cc](cc/sweep.report), 1.0085 for [buster-opt](opt/sweep.report) and 1.0032 for [buster-cxx](cxx/sweep.report). Each report shows its controls and the spread among copies.
