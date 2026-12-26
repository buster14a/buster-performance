# Additional C and ABI checks

Run these in the build directory after the language checks in [CORRECTNESS.md](CORRECTNESS.md). The host compiler is Clang 23.1.4. The other independent compiler is GCC 14.2.0 on Debian x86-64. None of these runs contributed time or counters to any speedup.

## Implicit includes and error paths

[370 rows](tests/extended.tsv) cover ten further groups on stock and 36 variants. Each group returned success. The last line of each report preserves known differences. This set includes the first ten groups listed in the loop below, including malformed inputs, error locations, declaration visibility, cross-references, driver and option handling. The top-level driver and optimizing compiler are stock siblings throughout.

The local machine has no Clang resource directory under `/usr/lib/clang/23`. Some checks require implicit include search and detect added command-line flags. For those checks only, I used a private directory with the same path length, changing one search-path literal during a separate build. [Every comparison](tests/header-search.tsv) against the original executable, including both siblings, differed at precisely six byte positions. There are two substitutions each of `u→t`, `s→m` and `r→p`. This retains path-based behavior but can miss problems specific to the distribution's installation. The timed executables use the unmodified system search path on the 9700X.

Use an isolated machine or disposable container with an unused `/tmp/lib`. The first directory creation fails if the name already exists. The collected files add a header and combine several runs in the same driver order.

```bash
S=$PWD
B=$(cd ../buster && pwd)
mapfile -d '' -t zen <zen5
(
    cd "$B"
    read -r -a oflags < <(sed -n 's/^buster-wf compile //p' tools/wavefront/drivers.flags)
    read -r -a olink < <(sed -n 's/^buster-wf link //p' tools/wavefront/drivers.flags)
    clang "${zen[@]}" "${oflags[@]}" -Isrc tools/wavefront/wf_driver.c -o "$S/bin/buster-wf" "${olink[@]}"
)
mkdir -m 700 /tmp/lib
mkdir -p /tmp/lib/clang
ln -sT "$(clang -print-resource-dir)" /tmp/lib/clang/23
mkdir -p extended/bin extended/search/buster/compiler
export E="$S/extended"

DRIVERS='buster-wf-cc folio sleeve region shelf drawer guard ledger2 words packet feed stripe plane deferred ordinal circuit rank frames descent quotient relay catalog pending rule edge join vault bank window arch duet inset ridge atlas hinge weave berth buster-wf buster-wf-opt'
{
for driver in $DRIVERS; do
    src=$driver
    case $driver in
        buster-wf-cc|buster-wf|buster-wf-opt) src=../buster;;
        ledger2) src=ledger;;
    esac
    pp=buster/compiler/c_wavefront_pp.c
    from=../buster/src/$pp
    if test -f "$src/src/$pp"; then from="$src/src/$pp"; fi
    sed 's|"/usr/lib/clang/"|"/tmp/lib/clang/"|' "$from" >"$E/search/$pp"
    ccfile=../buster/tools/wavefront/wf_cc.c
    if test -f "$src/tools/wavefront/wf_cc.c"; then ccfile="$src/tools/wavefront/wf_cc.c"; fi
    kind=buster-wf-cc
    case $driver in
        buster-wf) kind=$driver; ccfile=../buster/tools/wavefront/wf_driver.c;;
        buster-wf-opt) kind=$driver; ccfile=../buster/tools/wavefront/wf_opt_cc.c;;
    esac
    read -r -a cflags < <(sed -n "s/^$kind compile //p" ../buster/tools/wavefront/drivers.flags)
    read -r -a ldflags < <(sed -n "s/^$kind link //p" ../buster/tools/wavefront/drivers.flags)
    clang "${zen[@]}" "${cflags[@]}" -I"$E/search" -I"$src/src" -I../buster/src -I../buster/tools/wavefront -Ilab "$ccfile" -o "$E/bin/$driver" "${ldflags[@]}"
    printf '%s\t' "$driver"
    (cmp -l "bin/$driver" "$E/bin/$driver" || test $? = 1) |awk '{n++;a[$2 " " $3]++} END{print n, a["165 164"]+0, a["163 155"]+0, a["162 160"]+0}'
done
} >tests/paths.tsv
awk 'NF!=5 || $2!=6 || $3!=2 || $4!=2 || $5!=2 {exit 1} END{if(NR!=39)exit 1}' tests/paths.tsv
```

```bash
(
    cd "$B"
    DRIVERS='buster-wf-cc folio sleeve region shelf drawer guard ledger2 words packet feed stripe plane deferred ordinal circuit rank frames descent quotient relay catalog pending rule edge join vault bank window arch duet inset ridge atlas hinge weave berth'
    unset SUITES
export TMPDIR=/tmp E="$S/extended"
for driver in ${DRIVERS:-buster-wf-cc}; do
    export WF_CHECK_DRIVER="$E/bin/$driver"
    for name in ${SUITES:-preamble attributes diag outside errors names references tables driver options}; do
        extra=()
        case $name in
            preamble|options|driver) extra=("$E/bin/buster-wf");;
            errors|names|references|tables) extra=("$E/bin/buster-wf-opt");;
        esac
        rc=0
        timeout 330 "$S/bin/wf_gates" --fixture "$name" "$WF_CHECK_DRIVER" "$(command -v clang)" "${extra[@]}" >"$S/tests/$driver-$name.log" 2>&1 || rc=$?
        printf '%s\t%s\t%d\t' "$driver" "$name" "$rc"
        tail -1 "$S/tests/$driver-$name.log"
    done
done
) >tests/extended.tsv
awk -F'\t' '$3!=0 || $4=="" {exit 1}END{if(NR!=370)exit 1}' tests/extended.tsv
```

## Cross-compiler calls

The [27 base runs](tests/abi.tsv) cover stock and 26 experimental drivers. They use the actual unpadded drivers with [the include-path helper](lab/include-path.c), the stock optimizing sibling, Clang and GCC. The generator is the repository's `wf_calls`. Its [self-test](tests/wf_calls.self) deliberately injects bad reports before the final PASS. I normalized its random directory suffix. The invocation runs one job at a time.

Each execution reports **1,500 signatures and 23,700 caller/callee pairings**. The baseline has **181 wrong pairings**. At the signature level 1,468 are right and 32 are as listed. The checker counts 987 listed refusals. Clang and GCC differ on 32. The 0C driver participated in 1,500 signatures as caller and 1,446 as callee. The [full two-line report](tests/buster-wf-cc.calls.base) matches [byte for byte](tests/abi.sha) for every variant. There were zero unexpected results. This is a differential ABI check with known limitations, including cases the compilers disagree on or refuse. It does not certify every signature or target.

```bash
(
    cd "$B"
    clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_calls.c -o "$S/bin/wf_calls"
    "$S/bin/wf_calls" self-test >"$S/tests/wf_calls.self" 2>&1
    DRIVERS='buster-wf-cc folio sleeve region shelf drawer guard ledger2 words packet feed stripe plane deferred ordinal circuit rank frames descent quotient relay catalog pending atlas hinge weave berth'
    unset LIMIT
export TMPDIR=/tmp WF_CHECK_HEADERS=$(clang -print-resource-dir)/include
for driver in ${DRIVERS:-buster-wf-cc}; do
    export WF_CHECK_DRIVER="$S/bin/$driver"
    for config in base; do
        count=600
        if test "$config" = base; then count=1500; fi
        log="$S/tests/$driver.calls.$config"
        rc=0
        "$S/bin/wf_calls" run --config "$config" --cases "1..${LIMIT:-$count}" --known tests/wavefront/calls/known.tsv --cc "$S/bin/include-path" --opt "$S/bin/buster-wf-opt" --clang "$(command -v clang)" --gcc "$(command -v gcc)" --jobs 1 --no-shrink >"$log" 2>&1 || rc=$?
        printf '%s\t%s\t%d\t' "$driver" "$config" "$rc"
        tail -1 "$log"
    done
done
) >tests/abi.tsv
awk -F'\t' '$3!=0 || $4==""{exit 1} END{if(NR!=27) exit 1}' tests/abi.tsv
sha256sum -c ../original/tests/abi.sha
```
