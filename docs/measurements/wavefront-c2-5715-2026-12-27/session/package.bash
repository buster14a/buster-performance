#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
r=/workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
a=/workspace/c2-work/initial
s=/workspace/c2-src
d=/workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27/runs/26024aa7f
ids=(base $(awk 'NR>1 {print $1}' "$r/seeds.tsv"))
mkdir -p "$d/logs"
cd "$s"
test "$(git rev-parse HEAD)" = "26024aa7ff434c8013c06b9e750b89f694c0c2c9"
git diff --exit-code HEAD
sha256sum -c "$r/sources.sha256"
cd "$a/base/objects"
sha256sum *.o|cmp - "$r/clean.sha256"
sed -n 's/\t.*$/-wf.o/p' "$r/units.tsv" |sort |cmp - "$a/base/objects.list"
cp "$a/base/checker.jsonl" "$d/clean.jsonl"
cp "$a/controls.log" "$d/logs/controls.txt"
{
    printf '\n== Separate replay of --faults with the standalone checker ==\n'
    cat "$a/controls/objcheck/direct-faults.log"
    printf '\n== Accepted exceptions at the pin ==\n'
    cat "$s/tests/wavefront/objcheck/expected.tsv"
} >> "$d/logs/controls.txt"
{
    cd "$s"
    sha256sum build/wf_gates build/wf_objcheck build/capture build/seed build/pair
    cd "$a"
    sha256sum base/gate/buster-wf-cc controls/wf_objcheck controls/objcheck/O{0,2}/shapes/shapes.o
    sha256sum freeze/*.c
    sha256sum references/*/observe.o references/*/strong.o
} > "$d/tools.sha256"
{
    printf 'source\tcompiler\tinput_sha256\tresult\n'
    for ref in "$a"/references/*; do
        name=$(basename "$ref")
        for compiler in wf clang gcc; do
            object="$a/base/objects/$name-$compiler.o"
            if test "$compiler" = gcc; then
                if test -f "$ref/gcc-excerpt.o"; then compiler=gcc-excerpt; fi
                object=$ref/$compiler.o
            fi
            cmp "$ref/wf.out" "$ref/$compiler.out"
            printf '%s\t%s\t%s\t%s\n' "$name" "$compiler" "$(sha256sum "$object"|cut -d' ' -f1)" "$(cat "$ref/$compiler.out")"
            if test "$name" = init_addr; then
                cmp "$ref/wf.out" "$ref/far-$compiler.out"
                printf '%s+far\t%s\t%s\t%s\n' "$name" "$compiler" "$(sha256sum "$object"|cut -d' ' -f1)" "$(cat "$ref/far-$compiler.out")"
            elif test "$name" = function_truth; then
                cmp "$ref/strong-wf.out" "$ref/strong-$compiler.out"
                printf '%s+strong\t%s\t%s\t%s\n' "$name" "$compiler" "$(sha256sum "$object"|cut -d' ' -f1)" "$(cat "$ref/strong-$compiler.out")"
            fi
        done
    done
} > "$d/references.tsv"
cat "$a"/references/*/gcc.log > "$d/logs/gcc.txt"
printf 'id\tobject\treplay_hits\tchanged\tbaseline_reject\tchecker_reject\tfirst_rule\tfunctions\tfollowed\tobject_sha256\tproducer_sha256\tchecker_jsonl_sha256\n' > "$d/pairs.tsv"
printf 'id\tcwd_hits\tgates_exit\tchecker_exit\tprobe_exit\tprobe_output\tsecond_link_exit\talternate_jsonl_sha256\n' > "$d/probes.tsv"
: > "$d/targets.tsv"
for id in "${ids[@]}"; do
    f=$a/$id
    if test ! -f "$f/paired.tsv" && test "$id" != X3; then
        if test "$#" -gt 0; then continue; else exit 1; fi
    fi
    if test "$id" = X3; then
        if test ! -f "$f/done" && test "$#" -gt 0; then continue; fi
        test "$(cat "$f/gates.rc")" != 0
        test -z "$(ls -A "$f/objects")"
        grep -q 'BUSTER_C2_UNDECLARED' "$f/gates.log" "$f/gate"/build*.log
        {
            printf '== Baseline ==\n'
            cat "$f/gates.log"
            printf '\n== Example compiler diagnostic ==\n'
            head -16 "$f/gate/build_cc.log"
        } > "$d/logs/$id.txt"
        continue
    fi
    test "$id" = base || test -f "$f/replay/ok"
    test -s "$f/gate-checker.jsonl"
    {
        printf '== Baseline ==\n'
        cat "$f/gates.log"
        printf '\n== self-values.log ==\n'
        cat "$f/gate/self-values.log"
        printf '\n== Standalone checker ==\n'
        cat "$f/checker.log"
        printf '\n== Gate-built checker replay ==\n'
        cat "$f/gate-checker.log"
        if test "$id" != base; then
            printf '\n== Independent observation ==\n'
            cat "$f/replay/observe.out"
            if test -s "$f/replay/second-link.log"; then cat "$f/replay/second-link.log"; fi
            if test -s "$f/replay/bounds.txt"; then cat "$f/replay/bounds.txt"; fi
        fi
    } > "$d/logs/$id.txt"
    cat "$f/paired.tsv" >> "$d/pairs.tsv"
    if test "$id" != base; then
        printf '%s\t%s\n' "$id" "$(cat "$f/target.jsonl")" >> "$d/targets.tsv"
        alt=-
        if test -f "$f/replay/second-link.rc"; then alt=$(cat "$f/replay/second-link.rc"); fi
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$id" "$(wc -l < "$f/c2.hits")" "$(cat "$f/gates.rc")" "$(cat "$f/checker.rc")" "$(cat "$f/replay/observe.rc")" "$(cat "$f/replay/observe.out")" "$alt" "$(sha256sum "$f/gate-checker.jsonl" |cut -d' ' -f1)" >> "$d/probes.tsv"
    else
        printf 'base\t-\t0\t0\t-\t-\t-\t%s\n' "$(sha256sum "$f/gate-checker.jsonl"|cut -d' ' -f1)" >> "$d/probes.tsv"
    fi
done
cd "$d"
wc -l *.tsv *.jsonl |tail -7
du -sh .
cut -f1-9 pairs.tsv
cut -f1-7 probes.tsv
