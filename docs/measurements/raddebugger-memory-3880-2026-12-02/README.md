# RAD Debugger compiler peak memory

[Buster PR #3949](https://github.com/buster14a/buster/pull/3949) changes when the compiler releases checker scratch and when Tier 1 filters temporary debug locations. The comparison uses the RAD revision from [the #3880 handoff](https://github.com/buster14a/buster/issues/3880#issuecomment-7328910389).

## Results

The table gives the median of five compiles for each binary. RSS is the compiler process's peak resident memory during a single compile. Wall times are included for context on this shared machine.

| Unit | Tier | Base RSS | PR RSS | RSS change | Base wall | PR wall |
|---|---|---:|---:|---:|---:|---:|
| `raddbg_main.c` | Tier 0 | 1,876.1 MiB | 1,741.8 MiB | -7.2% | 3.62 s | 4.06 s |
| `raddbg_main.c` | Tier 1 | 3,207.8 MiB | 2,581.1 MiB | -19.5% | 7.00 s | 6.13 s |
| `sqlite3.c` | Tier 0 | 218.0 MiB | 218.0 MiB | 0.0% | 0.41 s | 0.33 s |
| `sqlite3.c` | Tier 1 | 398.1 MiB | 398.4 MiB | +0.1% | 1.29 s | 1.21 s |

On the same RAD input, clang 23.1.4 at `-O0 -g` peaked at 582.2 MiB and took 6.31 s (medians of five). Tier 0 incurred about 17,000 more minor page faults per RAD compile after returning checker pages. Its five wall times ranged from 2.87 to 4.68 s on the PR and from 3.28 to 8.03 s on the base. [Individual samples](peak-rss.tsv)

## Reproduction

- Compiler base `962a5c53f83426a281bae3e08aa5d8964cc822e5` and PR `35166af895009025bfeabb5ad8542d4d8baf86f7` were each built with `BUSTER_HOST_ARCH=vector BUSTER_DEBUG_INFO=0 ./build.sh --config Release --jobs 4`, using the repository's clang 23.1.4 toolchain. Both compiler binaries were copied to fresh regular files named `compiler`.
- RAD Debugger was pinned at `5b0d5f67a46af5fffa52322e95a116dabf393103`. The control used the official SQLite 3.53.2 amalgamation, with SHA-256 `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d` for `sqlite3.c`. Buster reported 6,302,026 tokens for RAD and 703,144 for SQLite.
- The machine was a shared Intel Xeon Platinum 8573C running x86-64 Linux. Every timed compile used affinity to CPUs 0–3, `BUSTER_EXIT_HELPER=0`, `BUSTER_CLANG_RESOURCE_DIR=$(clang -print-resource-dir)` and `SOURCE_DATE_EPOCH=1793812827`. The fixed epoch reproduces the clock string in `lnk.c`.
- Warm each compiler once on SQLite at each tier, then run one process at a time. Each pair visits RAD Tier 0, RAD Tier 1, SQLite Tier 0 and SQLite Tier 1. Run base first in odd pairs and PR first in even pairs. The five clang reference runs follow the paired samples.
- GNU time recorded `%M %e %U %S %R` for each process. The raw rows give peak KiB, elapsed seconds, user seconds, system seconds and minor page faults. Executable page residency affected the SQLite comparison when one compiler was measured directly in its build tree, which is why both timed binaries use the same copying procedure.

The graphical unit uses the same include paths, macros and compile options as Buster's `test-raddebugger` driver. With `RAD` set to the pinned RAD source tree, these Bash commands reproduce one sample at each tier. Use the same options without `--no-direct` or `--tier1` for the clang reference.

```bash
rad_args=(-c -O0 -g -DBUILD_DEBUG=1 -mcx16 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -w "-I$RAD/src/" "-I$RAD/local/" -DLNX_WM_ICON=1)
read -ra freetype_flags <<< "$(pkg-config --cflags freetype2)"
for tier in tier0 tier1; do
    tier_flags=(--no-direct)
    if [[ $tier == tier1 ]]; then tier_flags+=(--tier1); fi
    /usr/bin/time -f '%M %e %U %S %R' taskset -c 0-3 "$COMPILER" "${tier_flags[@]}" \
        "${rad_args[@]}" "${freetype_flags[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "raddbg-$tier.o"
    /usr/bin/time -f '%M %e %U %S %R' taskset -c 0-3 "$COMPILER" "${tier_flags[@]}" \
        -c -g -O0 -w "$SQLITE/sqlite3.c" -o "sqlite-$tier.o"
done
```

## Correctness

- Compared the complete objects from all five RAD unity units with `cmp` at each tier. All ten matched the baseline. Both SQLite objects also matched on every timed pair.
- Ran `llvm-dwarfdump --verify` on all ten RAD objects from each compiler. Every object finished with zero errors and its existing warnings matched the baseline.
- Ran `test-raddebugger --builds tier0,tier1,tape` on the pinned tree with the epoch unset, as required for tape admission. All eight runtime comparisons agreed with clang -O0, including radlink's reproducible Windows executable and the RDI generated from its PDB.
- `test-check-debug` passed 3,149 checks and `test-check-debug --parallel-only --cross-check` passed 507.
