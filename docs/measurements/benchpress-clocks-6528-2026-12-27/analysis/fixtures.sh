#!/usr/bin/env bash
# Local, isolated tests, no target machine. Build fixture-$tag and read-$tag first.
set -euo pipefail
export LC_ALL=C
unset BUSTER_SWEEP_PAUSE
root=$PWD
out=$1
mkdir "$out"
cd "$out"
# Both readers must give the same reports AND accepted cells at every checkpoint.
check_readers() {
    local expected=$1 name=$2 tag status
    for tag in base buster-6528; do
        status=0
        "$root/read-$tag" . "$name-$tag.tsv" >"$name-$tag.out" || status=$?
        test "$status" = "$expected"
    done
    cmp "$name-base.out" "$name-buster-6528.out"
    cmp "$name-base.tsv" "$name-buster-6528.tsv"
}
for scenario in changed inside over cut corrupt; do
    mkdir "$scenario"
    for variant in base off on; do
        mkdir "$scenario/$variant"
        (
            cd "$scenario/$variant"
            export SCENARIO=$scenario
            tag=buster-6528
            if [[ $variant == base ]]; then tag=base; fi
            export BUSTER_SWEEP_LOCK="$root/fixture-$tag"
            cmd=("$BUSTER_SWEEP_LOCK" --sweep)
            if [[ $variant == on ]]; then cmd+=(--clocks); fi
            "$BUSTER_SWEEP_LOCK" seed
            if [[ $scenario == corrupt ]]; then printf 'changed\n' >wavefront-inputs/fixture; fi
            status=0
            "${cmd[@]}" run . >run.log 2>&1 || status=$?
            if [[ $scenario == cut || $scenario == corrupt ]]; then
                test "$status" = 1
                check_readers 3 incomplete
                test "$(grep -c '^sleep 30$' run.log)" = 2
                grep -q '^sweep: stopped after three holds that failed$' run.log
                if [[ $scenario == cut ]]; then
                    test ! -f raw/p528-shell.raw
                    test -f raw/p528-shell.part/shell.raw
                    sha256sum raw/p0-*raw >prefix
                else
                    test "$(grep -c "^sweep: the files here aren't the manifest's" run.log)" = 3
                    printf 'trial\n' >wavefront-inputs/fixture
                fi
                SCENARIO=resume "${cmd[@]}" run . >>run.log 2>&1
                if [[ -e prefix ]]; then sha256sum --status -c prefix; fi
            else
                test "$status" = 0
            fi
            expected=0
            if [[ $scenario == over ]]; then expected=1; fi
            check_readers "$expected" final
            if [[ $variant == on ]]; then
                grep '^sweep-clock-v1' run.log >clocks.tsv
                if [[ $scenario == changed || $scenario == inside ]]; then
                    test "$(grep -c $'\tsuperseded\t' clocks.tsv)" = 1
                else
                    ! grep -q $'\tsuperseded\t' clocks.tsv || exit 1
                fi
                test "$(grep -c $'\toversize\t' clocks.tsv)" = 2
                test "$(grep -c $'\tcell\t.*\t31\t0$' clocks.tsv)" = 1
                grep -q $'\theld\t.*\t1\t0$' clocks.tsv
                # A mistyped key, hold key or wrong manifest cannot annotate this controller.
                for key in '000000003b9aca00.0000000g' '000000003b9aca00.00000001' '000000003b9aca00.00000000'; do
                    id=$(sha256sum manifest | cut -c1-16)
                    if [[ $key == *.00000000 ]]; then id=0000000000000000; fi
                    status=0
                    "$BUSTER_SWEEP_LOCK" --sweep superseded . "$id" "$key" >bad 2>&1 || status=$?
                    test "$status" = 2
                    ! grep -q '^sweep-clock' bad || exit 1
                done
            else
                ! grep -q '^sweep-clock' run.log || exit 1
            fi
            grep -v '^sweep-clock' run.log >plain
            sha256sum raw/*.raw >hashes
        )
    done
    for variant in off on; do
        for file in hashes plain final-base.out final-base.tsv; do
            cmp "$scenario/base/$file" "$scenario/$variant/$file"
        done
    done
    echo "$scenario OK"
done
test "$(grep -c '^sweep: held 45.65 s: 45.65 s timing 1 cells' changed/on/plain)" = 1
test "$(grep -c '^sweep: held 60.00 s: 60.00 s timing 4 cells' changed/on/plain)" = 3
cmp changed/on/hashes cut/on/hashes
cmp changed/on/hashes corrupt/on/hashes
cmp changed/on/hashes inside/on/hashes
# Replacing the manifest alone invalidates even a complete set.
cd changed/on
sed -i '1s/0002$/0003/' manifest
check_readers 3 wrong
grep -q 'another sweep' wrong-base.out
cp ../base/manifest .
echo "changed manifest rejected OK"
