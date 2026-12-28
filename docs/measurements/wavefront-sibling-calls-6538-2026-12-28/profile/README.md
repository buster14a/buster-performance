# Where the extra compiler work occurs

The [9700X comparison](../qualification/report.txt) automatically retested shell, Lua and c-testsuite at p2112 and musl and c-testsuite at p2640. The three p2112 ratios stayed over the gate. The change also moved some compiler routines relative to others. In particular, `wf_eval_expr` changed its page offset from 0xf90 to 0x330, `wf_lower_function_body_fast` from 0x6a0 to 0xa40 and `wf_opt_ssa_finalize` from 0x7e0 to 0x7f0. Five other tracked routines stayed put. The [placement log](../qualification/placements.txt) gives the full set.

To check how much extra work the compiler actually does, I counted block visits on the cloud EPYC host. The extra work is concentrated in K-Emit. The reviewed implementation tests exits even on branches that don't follow a call. It scans backward over physical copies before checking the call's IR opcode. The compiler entered this checker 1,465 times when compiling SQLite’s shell, which gained 137 sibling jumps. Some extra instructions run even when the check fails, including a reset of the pointer to the sibling arguments on every nonempty block.

## Counts on the pinned sources

The unit is one executed assembly instruction line in the compiler. See the [base](base/), [head](head/) and [local experiment](light/) TSV files. The K-Emit column groups `wf_opt_emit_func`, `wf_ke_ops`, `wf_ke_sibling` and `wf_ke_leave`, so moving the epilogue between functions does not hide its cost. Counts for the driver exclude linked library code, padding and raw data directives. The VM has no hardware PMU. These counts establish work and location. They cannot separate placement and instruction costs in Zen 5 wall time.

| Input | Base lines | Head lines | Change | Increase in K-Emit | Share of increase | Experiment lines | Change from base |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| shell | 112,032,760 | 112,470,791 | +0.391% | 344,105 | 78.6% | 112,282,418 | +0.223% |
| lua33 | 193,256,463 | 193,708,188 | +0.234% | 348,905 | 77.2% | 193,515,918 | +0.134% |
| ctest220 | 74,617,439 | 74,783,902 | +0.223% | 105,234 | 63.2% | 74,734,614 | +0.157% |
| musl1336 | 957,291,711 | 958,291,860 | +0.104% | 576,529 | 57.6% | 957,925,470 | +0.066% |
| sqlite3 | 378,248,824 | 379,781,190 | +0.405% | 1,310,247 | 85.5% | 379,048,894 | +0.212% |

| Input | Head checker entries | Experiment checker entries | Jumps after leave on both | Ordinary calls in base | Ordinary calls in head |
| --- | ---: | ---: | ---: | ---: | ---: |
| shell | 1,465 | 493 | 137 | 4,719 | 4,582 |
| lua33 | 2,122 | 626 | 168 | 4,237 | 4,069 |
| ctest220 | 703 | 209 | 6 | 829 | 823 |
| musl1336 | 2,499 | 582 | 296 | 4,911 | 4,615 |
| sqlite3 | 6,324 | 1,672 | 369 | 11,570 | 11,201 |

The [experimental patch](early-check.patch) checks the call count once per function, rejects non-call IR rows before the physical scan, keeps the successful sibling path separate from ordinary block emission and inlines the shared epilogue. This combination removed 43.0% of the extra lines on shell, 42.6% on Lua and 29.6% on c-testsuite. Total executed jump counts increased slightly on these three inputs. The experiment is separate from the PR and has **no hardware qualification**. The only hardware sweep measures the reviewed head.

The experiment and the PR produced identical bytes for [all 1,839 optimized objects](objects.sha256) in the object-checker gate. SHA-256 of that sorted list is `86620086542457824d9bef8469b79b8f890981c6042e5782c8fcd07a31a361ea`. The [object checks](light/objcheck.log), [independent fixtures, stack and unwind checks](light/controls.log) and [signature and aligned exit tests](light/review.log) passed. The objects for the 320 mixed argument permutations and the permanent tail fixture also matched the PR byte for byte.

## Reproduction on a vector host

[visits.c](visits.c) counts entries to blocks in Clang's assembly, splitting at calls as well as jump targets and fallthroughs. It follows the flag-preserving count and raw-exit approach of [blocks.c](../../wavefront-macro-body-bytes-2026-12-26/src/blocks.c). The count includes the original assembly lines only. I verified the reassembled, uninstrumented p2112 drivers against [the manifest](../qualification/manifest) byte for byte, then checked object output of each instrumented compiler against its own uninstrumented output. The [driver and assembly hashes](driver.sha256) identify the local builds.

Run the commands below for each of the base and head source checkouts and for a scratch copy of the head with `git apply "$profile/early-check.patch"`. Set `profile` to this directory, `o` to a separate absolute output directory per build, and `inputs` to the pinned inputs. Use Clang 23.1.4 in a Bash shell.

```sh
set -euo pipefail
export LC_ALL=C
mkdir -p "$o"
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
read -r -a compile < <(sed -n 's/^buster-opt compile //p' src/buster/app/drivers.flags)
read -r -a link < <(sed -n 's/^buster-opt link //p' src/buster/app/drivers.flags)
clang -O2 -Wall -Wextra -Werror "$profile/visits.c" -o "$o/visits"
clang "${host[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=2112 -Isrc -S src/buster/app/opt.c -o "$o/driver.s"
clang -DWF_PAD_BYTES=2112 -c src/buster/tools/dev/pad.c -o "$o/pad.o"
cd "$o"
./visits driver.s >record.s
clang -march=x86-64-v4 pad.o driver.s -o check "${link[@]}"
clang -march=x86-64-v4 pad.o record.s -o record "${link[@]}"
sha256sum check driver.s
src=$inputs/corpus/sqlite
mapfile -t units < <(printf '%s\n' "$inputs"/lua/src/*.c | grep -v '/luac.c$')
test "${#units[@]}" = 33
c="$inputs/corpus"
m="$c/libc/musl"
mapfile -t musl < <(printf '%s\n' "$m"/src/*/x86_64/*.c "$m"/src/*/*.c | awk -F/ '!seen[$NF]++')
tests=("$inputs"/c-testsuite/tests/single-exec/*.c)
test "${#musl[@]}" = 1336
test "${#tests[@]}" = 220
for corpus in shell lua33 sqlite3 ctest220 musl1336; do
    case "$corpus" in
      ctest220) args=(-w -c "${tests[@]}") ;;
      musl1336) args=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$m/arch/x86_64"
                      "-I$m/arch/generic" "-I$c/musl-generated/obj/src/internal" "-I$m/src/include"
                      "-I$m/src/internal" "-I$c/musl-generated/obj/include" "-I$m/include" -c "${musl[@]}") ;;
      shell) args=(-w -c "-I$src" "$src/shell.c" -o shell.o) ;;
      sqlite3) args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$src" "$src/sqlite3.c" -o sqlite3.o) ;;
      lua33) args=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${units[@]}") ;;
    esac
    for kind in check record; do
        mkdir -p "$corpus/$kind"
        (cd "$corpus/$kind" && "$o/$kind" "${args[@]}" -O2 3>visits.raw && sha256sum *.o >files)
    done
    cmp "$corpus/check/files" "$corpus/record/files"
    ./visits driver.s "$corpus/record/visits.raw" >"$corpus.tsv"
    objdump -d "$corpus"/check/*.o | awk '/\tcall[q ]/{c++} /\tjmp[q ]/ && leave {j++} {leave=/\tleave/} END {print c,j+0}'
done
```

For the 1,839-object comparison run `wf_gates --only objcheck` with the respective driver and the same inputs after the build gate, preserving the temporary directory with `--keep-tmp`. In each run's `objcheck/O2`, use `find . -name '*.o' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum` and compare the two lists.
