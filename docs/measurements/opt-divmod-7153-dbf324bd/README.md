# Sharing an x86 divide in Wavefront Opt

[PR #7214](https://github.com/buster14a/buster/pull/7214) covers the same-block, variable-divisor cases of
[issue #7153](https://github.com/buster14a/buster/issues/7153). [The source review](https://github.com/buster14a/buster/pull/7214#issuecomment-8268023290)
cleared the head below. [revisions.tsv](revisions.tsv) includes the tree IDs.

| Revision | Commit |
| --- | --- |
| Main | `02060f956f6a64a779051e7b1e56303e1c5967dc` |
| PR | `dbf324bd74e1381634de91d6c475f3bfa297c8cf` |

## Generated instructions and results

I compiled the PR's [divmod.c](https://github.com/buster14a/buster/blob/dbf324bd74/src/samples/compiler/opt/exec/divmod.c)
with both zero-padding drivers at `-O2 --opt-strict --opt-verify --opt-list`. Clang 23.1.4 compiled the caller separately
with `-O2 -DCALLER`. Both versions passed the caller's checks. The new disassembly check [rejects the base](checks/control.log).

Compare [main](checks/base-final.dis) with [the PR](checks/head-final.dis), from `objdump -d -Msuffix --no-show-raw-insn`.
Each signed and unsigned 32- and 64-bit pointer-output function drops from two divides to one, with either store first.
Two interleaved pairs drop from four to two. With a saved divisor, `29 / 6` can write 4 through an alias and the remainder
is still 5. A reload through the original pointer now sees 4. In that case the code keeps two divides and the remainder is 1.

The caller exercises the following inputs in both orders, checking quotient and remainder separately.
The input matrix omits division by zero and the signed minimum divided by −1.

| Type | Dividend | Divisor | Quotient | Remainder |
| --- | ---: | ---: | ---: | ---: |
| Signed 32 | −29 | 6 | −4 | −5 |
| Unsigned 32 | 4294967295 | 6 | 715827882 | 3 |
| Signed 64 | −9223372036854775808 | 3 | −3074457345618258602 | −2 |
| Unsigned 64 | 18446744073709551615 | 6 | 3074457345618258602 | 3 |

## Runtime on the Ryzen 7 9700X

The [object comparison](runtime/objects.txt) found 72 identical pairs out of 74. SQLite's amalgamation changed in both
modes. This calls for the full runtime comparison. [The manifest](runtime/manifest) identifies the inputs, the builds and
the three sets of paired results. Check it from this record's root with `sha256sum -c runtime/manifest`.

I used [samerun.sh](../wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh) and the
[measurement kit](../wavefront-o1-types-2026-12-30/runtime/) at `56660d12bb` in buster-performance.
The [input hashes](runtime/inputs.sha256) include the drivers and [SQLite 3.53.2's speedtest1.c](https://github.com/sqlite/sqlite/blob/version-3.53.2/test/speedtest1.c).
Both drivers used `-O2 --opt-strict --opt-verify` to build the programs in [base.build](runtime/base.build)
and [head.build](runtime/head.build). Clang 23.1.4 at `-O2` built the [reference](runtime/c23x.build).
The kit uses pads of 0, 1,040 and 2,096 bytes and three orders of the Lua objects.
I followed the [common-input recipe](../wavefront-opt-tail-merge-5763-2026-12-27/steps.md)
with the pinned Wavefront inputs, the PR's Lua scripts, Debian 13 system headers and
`-fdebug-compilation-dir=/workspace/scratch` for the debug input. The [runtime hashes](runtime/runtime.sha256)
were verified on the 9700X before execution.

Each of the three runs took the shared lock separately. With `K` from 0 to 2 and a fresh directory `D` on
`/dev/shm`, each ran this command under a 115-second timeout.

```sh
taskset -c 2 ./trial base head "$K" 25 "$D" mix1 main rad arithmetic calls closures strings tables
```

All warm-up answers matched Clang. Each round alternated the order of the builds for each workload. The harness
checked every timed answer except mix1, whose fixed verification digest is checked during warm-up. All 1,200
[observations](runtime/results/) had full counter coverage. The kit's [table](runtime/table.md) gives the median
of three per-placement ratios of medians. Each workload is within the limit by that measure.

Two individual placements were above the thresholds. At placement 0 radbin took 1.0102 times the cycles of main,
and at placement 2 Lua calls took 1.0264 times the cycles. These executables were byte-identical across builds in all
three placements. The SQLite programs differed, and every placement of each stayed within 1%. These results show
the variability of the controls and do not establish an end-to-end speedup.

## Compiler timing on the Ryzen 7 9700X

Only `buster-opt` compiles this change. I used the default SQLite and shell profile for this local B2 change.
The [full report](opt/report.md) identifies measurement `7a5c51afbdb60054` and both source trees.
[Placement checks](opt/placements.txt) passed for both builds. The [manifest](opt/manifest) and
[raw samples](opt/raw/) cover all 16 cells. The driver name on disk is `buster-cc` for all sweeps.
The tool checked that both sides actually ran `buster-opt -O2`.

| Corpus | Mean head/base time | Slowest placement | Main again | Main copy spread |
| --- | ---: | ---: | ---: | ---: |
| sqlite3 | 1.0007 | 1.0044 | 0.9991 | 0.84% |
| shell | 1.0009 | 1.0035 | 0.9996 | 0.47% |

All placements passed on the first attempt. The sweep used four fresh copies per build, alternating the two
orders of main and head, and stopped after 13–17 rounds under the tool's early-stop rule. The largest observed
increase in compile time was 0.44% against the 1% limit.

I used the repository toolchain's Clang 23.1.4 and each revision's release flags. From the PR checkout with
`origin/main` at the base above, `INPUTS` from `fetch-pinned wavefront`, and `S` an empty directory, the commands were

```sh
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_SWEEP_CORPORA=sqlite3,shell build/wf_bench --sweep build "$S" "$INPUTS"
build/wf_bench --sweep send "$S" codex-7153-dbf324bd 'Max 2 · #7153 · Get two results from one divide' https://github.com/buster14a/buster/pull/7214
build/wf_bench --sweep report "$S"
```

The timing tool used the normal 9700X lock and queue. The client transported its SSH commands over the Cloud
environment's managed Tailscale connection.

## Exhaustive fault injection

On the reviewed head, the Clang 23.1.4 vector build of `wf_opt_b2_test` had SHA-256
`4314e22f45d69c1a0866d90e45876179b2496aa9a4361e7c7de53b1495e5376e`.
The [eight focused cases](checks/cases.txt) ran through `--exec --only-fn` on 7,564 inputs.
I also ran `wf_opt_b2_test --exec --every-fault` across the full generator, with no case filter.
It exited 0. [The log](checks/every-fault.log) records the following results.

- 42,362 functions matched the IR on 3,279,422 inputs. Native execution matched on 3,085,527 inputs.
- The checker rejected 9,350,777 of 9,582,826 mutations. Its independent check classified the rest as harmless.
  It caught all 1,150 wrong-register mutations for call and division results.
- All 65,479 planted native faults were detected.
