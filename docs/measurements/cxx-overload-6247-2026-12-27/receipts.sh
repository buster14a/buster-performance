#!/bin/bash
# Called from the record after inputs.sh and plants.sh.
set -euo pipefail
out=$(realpath "$1")
base=../cxx-rust-x0-6135-2026-12-23/budget
mkdir -p calls
(cd "$out"; sha256sum --quiet -c oracle.sha256; sha256sum --quiet -c checked.sha256)
cp "$out"/{oracle,checked}.sha256 .
for u in fixtures containers regex ranges llvm json; do
    "$out/audit" "$out/$u.ref" "$out/$u.got" >&2
    {
        printf 'row\tkind\tcandidates\tfit\ttemplates\ttry_deduction\tviable\tconversions\tbindings\tinferred\treason\tclang\tchosen\tattempt\n'
        paste "$out/$u.detail" "$out/$u.ref" "$out/$u.got" <(od -An -tu1 -w1 -v "$out/$u.attempt") | awk -F'\t' '
            NF!=17 || $17 !~ /^ *[01]$/ || $1!=NR || $12!=$1 || $14!=$1 || $16!=$11 || ($11=="ok" ? $15!=$13 : $15!=0) {exit 1}
            {print $1"\t"$2"\t"$3"\t"$4"\t"$5"\t"$6"\t"$7"\t"$8"\t"$9"\t"$10"\t"$11"\t"$13"\t"$15"\t"($17+0)}
        '
    } > "calls/$u.tsv"
done
printf 'unit\tcalls\tanswered\tunsupported\tattempt\tmulti\tdeduction\tviable_multi\ttemplate_winners\tinferred_winners\ttype_args\tinferred_args\tcandidates\tanswered_candidates\tx0_choices\n' > coverage.tsv
printf 'unit\tkind\treason\tcount\n' > unsupported.tsv
for u in containers regex ranges llvm json; do
    calls=$(awk -v u="$u" '$1==u { n+=$3 } END{ print n }' "$base/calls.tsv")
    choices=$(awk -v u="$u" '$1==u { n+=($2 ~ /-instances$/ ? $4 : $5) } END{ print n }' "$base/choices.tsv")
    awk -v unit="$u" -v calls="$calls" -v choices="$choices" '
        BEGIN{OFS="\t"}
        NR>1 {
            candidates+=$3
            attempted+=$14
            if ($11=="ok") {
                answered++; multi+=($4>1); deduction+=($6>0); viable+=($7>1);
                templates+=($9>0); inferred+=($10>0); vars+=$9; args+=$10; hits+=$3
            }
        }
        END {
            if (NR!=calls+1 || !answered || !choices) exit 1
            print unit,calls,answered,calls-answered,attempted,multi,deduction,viable,templates,inferred,vars,args,candidates,hits,choices
        }
    ' "calls/$u.tsv" >> coverage.tsv
    awk -v unit="$u" 'BEGIN{OFS="\t";split("function member operator constructor",kind)}
        NR>1 && $11!="ok" {n[kind[$2+1]"\t"$11]++}
        END{for(i in n) print unit,i,n[i]}' "calls/$u.tsv" | LC_ALL=C sort >> unsupported.tsv
done
