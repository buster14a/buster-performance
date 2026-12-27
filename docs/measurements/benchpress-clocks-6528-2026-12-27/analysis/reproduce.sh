#!/usr/bin/env bash
# Run offline on Linux. No host access, qualification job, or compiler timing.
# Arguments: full buster clone, full buster-performance clone, NEW scratch directory.
set -euo pipefail
export LC_ALL=C
unset BUSTER_CAMPAIGN_DIRECTORY BUSTER_SWEEP_DRIVER BUSTER_SWEEP_CORPORA BUSTER_SWEEP_LOCK BUSTER_SWEEP_PAUSE
[[ $# == 3 ]] || { echo "usage: bash $0 BUSTER PERFORMANCE NEW_DIRECTORY" >&2; exit 2; }
b=$(realpath "$1")
p=$(realpath "$2")
r=$(cd "$(dirname "$0")/.." && pwd -P)
record=docs/measurements/benchpress-clocks-6528-2026-12-27
mkdir "$3"
cd "$3"
src="$r/analysis"
cc=${CC:-clang}
flags=(-std=c17 -Wall -Wextra -Werror -O2)
if [[ ${SANITIZE:-0} == 1 ]]; then
    flags+=(-O1 -g -fno-sanitize-recover=all -fno-omit-frame-pointer -fsanitize=address,undefined)
    # The production one-shot CLI retains text until exit.
    export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
fi

# All local artifacts are data. Never run a file from a samples archive.
restore() {
    local rel=$1 commit blob
    if [[ -f $r/$rel ]]; then
        cp "$r/$rel" "$2"
    else
        read -r blob commit < <(awk -F '\t' -v rel="$rel" '$1==rel {print $3,$4}' "$r/ARCHIVED.tsv")
        test "$(git -C "$p" rev-parse "$commit:$record/$rel")" = "$blob"
        git -C "$p" show "$commit:$record/$rel" >"$2"
        test "$(git hash-object "$2")" = "$blob"
    fi
}

for name in archive_log names pack turns profile kernel metrics calibrate ledger shadow windows hooks health admission; do
    "$cc" "${flags[@]}" "$src/$name.c" -lm -o "$name"
done
cp "$src"/{compare,fixtures,archive,reject,aux,synthetic,test-edges}.sh .
for tag in base buster-6528; do
    rev=4f3f37c276507f7566ebd900566d800da129f75e
    if [[ $tag == buster-6528 ]]; then rev=9abcd404c16b635becf2bee9d4152e303abc7bf5; fi
    mkdir "$tag"
    git -C "$b" archive "$rev" src/buster | tar -xf - -C "$tag"
    inc="-I$tag/src/buster/tools/dev"
    "$cc" "${flags[@]}" "$inc" "$src/reader.c" -o "read-$tag" -lm
    "$cc" "${flags[@]}" "$inc" "$src/aux_reader.c" -o "aux-$tag" -lm
    "$cc" "${flags[@]}" "$inc" "$src/fixture.c" -o "fixture-$tag" -lm -Wl,--wrap=clock_gettime,--wrap=sleep
done
./archive_log --self-test
bash fixtures.sh trials
bash reject.sh trials
bash test-edges.sh
for d in trials/*/on; do
    gold="$r/fixtures/$(basename "$(dirname "$d")")"
    ./turns <"$d/clocks.tsv" >"$d/turns.tsv" 2>"$d/runs.tsv"
    for file in clocks turns runs; do cmp "$d/$file.tsv" "$gold/$file.tsv"; done
done
./profile <"$r/probe/cost.tsv" >profile.tsv
cmp profile.tsv "$r/probe/profile.tsv"

cp "$r/archive/sources.tsv" .
bash archive.sh "$p" historic >restored
while IFS=$'\t' read -r id dir rev; do
    dst=matched/$id
    mkdir -p "$dst"
    git -C "$p" archive "$rev:$dir" manifest raw | tar -xf - -C "$dst"
    cp "$r/archive/$id/log.tsv" "$dst/"
    echo 'AMD Ryzen 7 9700X 8-Core Processor' >"$dst/machine"
done <"$r/archive/supplement.tsv"
bash compare.sh historic/* >checked.tsv
bash compare.sh matched/* >supplementary.tsv
./pack --shadow historic/* >archive-model.tsv
./pack --shadow matched/* >adjacent-model.tsv
for file in checked supplementary archive-model adjacent-model; do cmp "$file.tsv" "$r/archive/$file.tsv"; done
echo "Archive and adjacent replay match"

# Later public results corroborate the follow-up. Never add them to the live count.
while IFS=$'\t' read -r id rev dir; do
    [[ $id =~ ^[0-9a-f]{16}$ && $rev =~ ^[0-9a-f]{40}$ && $dir == docs/measurements/* ]]
    dst=after/$id
    mkdir -p "$dst"
    git -C "$p" archive "$rev:$dir" manifest raw | tar -xf - -C "$dst"
    git -C "$p" show "$rev:$dir/run.log" | ./archive_log >"$dst/log.tsv"
    echo 'AMD Ryzen 7 9700X 8-Core Processor' >"$dst/machine"
done <"$r/archive/after-sources.tsv"
bash compare.sh after/* >after-readers.tsv
./pack --shadow after/* >after-model.tsv
cmp after-readers.tsv "$r/archive/after-readers.tsv"
cmp after-model.tsv "$r/archive/after-model.tsv"
echo "Later public receipts and logged turns match"

# Controls and retained runs. Skip empty intake directories. All receipt
# indexes are regenerated, including over-limit and incomplete results.
for group in controls earlier observed; do
    for manifest in "$r/$group"/*/manifest; do
        [[ -f "$manifest" ]] || continue
        d=$(dirname "$manifest")
        id=$(basename "$d")
        dst="$group/$id"
        mkdir -p "$dst"
        cp "$d"/{manifest,log.tsv} "$dst/"
        echo 'AMD Ryzen 7 9700X 8-Core Processor' >"$dst/machine"
        if [[ -s "$d/source.tsv" ]]; then
            IFS=$'\t' read -r rev dir <"$d/source.tsv"
            git -C "$p" show "$rev:$dir/manifest" | cmp "$dst/manifest" -
            git -C "$p" archive "$rev:$dir" raw | tar -xf - -C "$dst"
        else
            restore "$dst/raw.tar.xz" "$dst/raw.tar.xz"
            tar -xJf "$dst/raw.tar.xz" -C "$dst" raw
        fi
        (cd "$dst" && sha256sum --strict --quiet -c "$d/raw.sha256")
        bash compare.sh "$dst" >>readers.tsv
        cmp "$dst/base.tsv" "$d/base.tsv"
        if [[ $group == controls ]]; then
            cmp -n "$(wc -c <"$dst/base.out")" "$dst/base.out" "$d/report.md"
            cp "$d/clocks.tsv" "$dst/"
            ./turns <"$dst/clocks.tsv" >"$dst/turns.tsv" 2>"$dst/runs.tsv"
            for file in turns runs; do cmp "$dst/$file.tsv" "$d/$file.tsv"; done
        fi
    done
done
./pack --shadow earlier/* >retained.tsv
cmp retained.tsv "$r/earlier/retained.tsv"
echo "Control and retained readers agree"

for file in trace extra edges activity.log; do
    if [[ -f $r/live/$file ]]; then
        cp "$r/live/$file" .
    else
        restore "live/$file.xz" "$file.xz"
        xz -dc "$file.xz" >"$file"
    fi
done
read -r elapsed <"$r/live/seconds"
./kernel trace extra edges "$elapsed" "$r/live/early-other.tsv" activity.log >coverage.txt
./health >health.tsv
./metrics <holds.tsv >service.tsv
./admission <holds.tsv >admission.tsv
cp "$r/live/jobs.tsv" .
./hooks "$elapsed" <holds.tsv >ci.tsv
./ledger "$elapsed" controls/???????????????? observed/???????????????? >evidence.tsv
./shadow <holds.tsv >shadow.tsv
./windows "$elapsed" <holds.tsv >hours.tsv
./calibrate "$(awk 'NR==1 && $2=="origin" {print $3}' trace)" controls/???????????????? >cal.tsv
./pack --exact controls/???????????????? >control-model.tsv
for file in coverage.txt {events,holds,requests,admission,waits,exposure,service,evidence,accounts,rates,shadow,hours,sensitivity,ci,health}.tsv; do
    cmp "$file" "$r/live/$file"
done
for file in cal costs control-model; do cmp "$file.tsv" "$r/controls/$file.tsv"; done
echo "Live replay, controller clocks, service, waits, completions and projections match"
