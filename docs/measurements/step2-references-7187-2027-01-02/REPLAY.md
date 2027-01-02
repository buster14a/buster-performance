# Offline replay

All commands below use Bash in the record directory. The checker needs a C17 compiler, OpenSSL libcrypto and its headers, GNU objcopy and a writable current directory. Each invocation creates a private directory there and removes it on exit. The flags in the matrix are data. The runner constructs argv directly. No downloads, gate tools, services or timing runs are involved.

## Start with the record alone

Use Linux x86-64 and Clang 23.1.4 on PATH for the independent macro check. No Buster checkout or Buster binary is needed here or for checking a future driver against the recorded answers.

```sh
set -euo pipefail
record=$PWD
out=$(mktemp -d)
sha256sum -c SHA256SUMS
clang -std=c17 -O2 -Wall -Wextra -Werror -Wpedantic check.c -lcrypto -o "$out/check"
"$out/check" clang 2>"$out/clang.txt"
cmp clang.txt "$out/clang.txt"
```

This regenerates the recipes in order and checks all 851 rows against the table. On each row Clang compiles a separate data-only unit with the original options following `-fno-pic -U__tune_k8__`. Its initialized `int` array contains the marker 7187 and pairs of presence and value. The checker reads the full `.data` section and compares every element. No object from Clang supplies a Buster byte expectation. A final PIC refusal has no observable Buster macros. Only Clang checks that row's four values.

`targets.txt` lists the 65 names whose definitions differ across the five fixed targets. The following independently reconstructs the list from an empty input. Each varying definition in this version has value 1 when present. Matrix characters follow this file's order. The six individual extra `-m` differences in `clang.txt` are checked in both directions. The checker requires their exact Clang answers before comparing the corresponding frozen answers.

```sh
for cpu in x86-64 x86-64-v2 x86-64-v3 x86-64-v4 znver5; do
    clang -O0 -march="$cpu" -dM -E -x c /dev/null > "$out/$cpu.mac"
done
LC_ALL=C sort "$out"/*.mac | uniq -c | awk '$1 != 5 {print $3}' | cmp targets.txt -
```

## Rebuild the external inputs if needed

Start with a local Buster Git repository containing both revisions and the tools already installed. Replace `BUSTER` with its absolute path. `out` is the fresh directory from above. The build uses each tree's own flags and the [hosted search recipe](https://github.com/buster14a/buster/blob/886c9a1408d7c34f16e556ddbc3d32ce63b24ddb/.github/workflows/search.yml#L195-L214). The two archives are disposable.

```sh
: "${BUSTER:?set BUSTER to a local Buster repository}"
mkdir "$out/plan" "$out/frozen"
git -C "$BUSTER" archive 1c55876969719d3eedacc71ac22f4bda737e7f53 | tar -xf - -C "$out/plan"
git -C "$BUSTER" archive 886c9a1408d7c34f16e556ddbc3d32ce63b24ddb | tar -xf - -C "$out/frozen"
export BUSTER_TOOLCHAIN=path
build_driver_pair()
{
    local host=$1
    mkdir -p "build/$host"
    mapfile -d '' -t flags < <(BUSTER_HOST_ARCH="$host" ./build.sh print-host-flags)
    test "${#flags[@]}" -gt 0
    printf '%s\n' "${flags[*]}"
    for driver in cc opt; do
        read -r -a compile < <(sed -n "s/^buster-$driver compile //p" src/buster/app/drivers.flags)
        read -r -a link < <(sed -n "s/^buster-$driver link //p" src/buster/app/drivers.flags)
        out="build/$host/buster-$driver"
        clang -fno-stack-protector "${flags[@]}" "${compile[@]}" -Isrc -c "src/buster/app/$driver.c" -o "$out.o"
        clang "$out.o" -o "$out" "${link[@]}"
        sha256sum "$out"
    done
}
(cd "$out/plan" && build_driver_pair vector)
(cd "$out/frozen" && build_driver_pair vector && build_driver_pair v3)
(cd "$out/frozen" && clang -std=c17 -O2 -Wall -Wextra -Werror src/tests/compiler/tokfuzz.c -o build/wf_tokfuzz)
(cd "$out" && sha256sum -c "$record/binaries.sha256")
```

The recording machine was a Debian 13 Linux x86-64 VM, AMD EPYC 9V74, glibc 2.41, GNU binutils 2.44, GCC 14.2, OpenSSL 3.5.7 and LLVM/LLD 23.1.4 at `7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`. The Clang executable SHA-256 was `c336d48383874cffaab0dc4c5c359456d871f21380b746520dde5c7f4c125a67`. Both Buster pins use the same [locked LLVM archive](https://github.com/buster14a/buster/blob/886c9a1408d7c34f16e556ddbc3d32ce63b24ddb/src/buster/tools/ci/hosted-tools.lock). The static links depend on the local system libraries. A different binary hash is a different build. Use `rebuilt` instead of `frozen` to test such a build for behavioral agreement, and report its identity separately. Both forms check the roles with `-mavx2` and named unsupported target options. The vector binaries require the [vector host features](https://github.com/buster14a/buster/blob/886c9a1408d7c34f16e556ddbc3d32ce63b24ddb/docs/hosts.md).

## Replay with frozen programs

```sh
plan="$out/plan/build/vector"
now="$out/frozen/build"
inc="$(clang -print-resource-dir)/include"
pair=("$plan/buster-cc" "$plan/buster-opt")
"$out/check" frozen "${pair[@]}"
"$out/check" wrong "${pair[@]}" | cmp wrong.tsv -
"$out/check" limits253 "${pair[@]}" | cmp limits253.tsv -
"$out/check" limits254 "$now/vector/buster-cc" "$now/vector/buster-opt" | cmp limits254.tsv -
"$out/check" native "$plan/buster-opt" > "$out/native.tsv"
"$out/check" modes "$now" "$inc" | cmp modes.tsv -
```

`frozen` verifies the exact design binary hashes and the matrix. Each byte case compiles `object.c` and the separate values probe in fresh processes. The recorded SHA-256 covers the entire file. Compilation appends `-w -c SOURCE -o OBJECT`. The output path must start absent. Only a normal exit 0 with a fresh regular object counts as success. Refusals require exit 1, the designated error and no output. Each explicit row separately checks that the original user definitions fit without PIE and records no byte hash. The extra synthetic call is an overflow control, never the expected output. `capture` writes a new table to stdout only, for comparison in a scratch directory. Ordinary checks never regenerate their own golden file.

`native.tsv` is the result on this CPU. Use the same host for both sides. `wrong.tsv` compares the bad recipes to the pinned table. [The failing invocations](rejections.tsv) use `cc` and `opt` for the design pair and `new-cc` and `new-opt` for the vector pair in `now`. Substitute those paths after `check`. Append `"$inc"` for `future-modes`. Each must return 1 with the given text.

## Reproduce the search result independently

The source [modes table](https://github.com/buster14a/buster/blob/886c9a1408d7c34f16e556ddbc3d32ce63b24ddb/src/samples/compiler/search/modes.tsv) has the search hash `84c3dd2616d3d55684becc2682e5d852403028ca9c19f74e51d5d4f18988db06`, including the `buster-search-modes-0` tag and newline. The resource directory is passed as `-isystem` because this VM lacks the hosted image's `/usr/lib/clang/23` link. The direct checker uses `-iquote .` for the local unit. No system directories need changing.

```sh
(
    cd "$out/frozen"
    modes=src/samples/compiler/search/modes.tsv
    { printf 'buster-search-modes-0\n'; cat "$modes"; } | sha256sum
    for host in vector v3; do
        rc=0
        build/wf_tokfuzz replay 7298245:values/read_again_main:0 \
            --unit-file src/samples/compiler/values/read_again_main.c \
            --modes "$modes" --profile "$host/base/pie" --clang clang --gcc gcc \
            --flag -isystem --flag "$inc" --print-mutant --dir "$out/replay-$host" \
            > "$out/$host.raw" 2>&1 || rc=$?
        test "$rc" = 1
        cmp "$record/$host.raw" "$out/$host.raw"
        cmp "$record/replay.c" "$out/replay-$host/replay.c"
    done
)
```

`valid.c` is the unchanged [Buster sample](https://github.com/buster14a/buster/blob/886c9a1408d7c34f16e556ddbc3d32ce63b24ddb/src/samples/compiler/values/read_again_main.c). `replay.c` is the exact `wf_tokfuzz` edit repeating token 14, `long`. Both retain their upstream notices under Apache-2.0 WITH LLVM-exception. The macro name list comes from the Clang commands above ([LLVM terms](../../../LICENSES/LLVM.txt)). Other data are outputs of the described fixture invocations. No compiler or system headers are bundled.

## Exercise both outcomes without a candidate

The [stand-in and its nine fault checks](CONTROLS.md#replay-the-candidate-interface) use the same paths and variables. The positive run checks the interface. Each negative run verifies the first rejecting row and the error text.

## Test a future implementation

```sh
"$out/check" candidate "$driver"
"$out/check" native "$plan/buster-opt" "$driver"
"$out/check" future-modes "$driver" "$inc"
```

Pass the separate Step 2 executables one at a time. For a future subcommand driver append `cc` to each invocation. The candidate always gets the original flags with the numbered arguments expanded. `candidate` checks the table without needing the frozen pair. `native` compares live with the same-host optimizer. `future-modes` uses the real PIE options on each search unit. These commands intentionally fail on the old drivers. No passing candidate, optimizer timing, saved-engine reuse, or performance qualification is implied.
