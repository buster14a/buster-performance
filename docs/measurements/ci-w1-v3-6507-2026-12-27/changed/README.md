# Identical commands on a changed source tree

[Main at #6552](https://github.com/buster14a/buster/commit/5fa706482c7a20bfcda6522cb5ef19ffd2a84f51) shows how a match by name and command can go wrong. I exported [the exact candidate](base.txt) at the next source change to the files in the 12 matched compiles. This is a focused repetition of w1's secondary build and v3-2. The full inventory, vector and reduced-build experiments are at [Mod 2](../post/README.md).

The [selector](targets.tsv) stayed the same. The 73 relevant IDs and 90 [bindings](tests.tsv) have the same text, at shifted line numbers. The [last merge](https://github.com/buster14a/buster/compare/c4efa31fbafa80f047b41b40a0d2695668488332...5fa706482c7a20bfcda6522cb5ef19ffd2a84f51) changed `lower.c`, `lower_decl_phrase.c` and `lower_walk_expr.c`. Earlier merges added an unrelated sandbox fixture, a leak scan in a separate fuzzer and a change to the nightly observer. None of those earlier files were in v3-2's dependency list.

I also checked [the next main commit, #6558](https://github.com/buster14a/buster/compare/5fa706482c7a20bfcda6522cb5ef19ffd2a84f51...5160460ab17416493582f3a9b00ae73c2e239dc5). It added only `docs/pr-evidence.md` and `docs/pr-evidence-trial.md`. A Git diff excluding `docs` was empty. The build observations and candidate checks below apply only to `5fa706482`.

## What changed when the commands stayed the same?

All 32 entries in [w1's trace](second.argv.tsv), including the probes and three static links, matched the [Mod 2 trace](../post/second.argv.tsv) after sorting the commands. Argument order **within** a command stayed fixed. All 6,889 dependency positions across the secondary build have the same paths in the same order within each compile. There are 483 distinct files, including 126 in the checkout. The three changed sources appear together in 13 compiles.

| Group within w1's second build | Same argv | Changed dependency bytes and preprocessed output | Different output |
| --- | ---: | ---: | ---: |
| Also built by v3-2 | 12 / 12 | 6 / 12 | 6 / 12 |
| Other compiles | 12 / 12 | 7 / 12 | 7 / 12 |
| Separate static links | 3 / 3 | Their object inputs changed | 3 / 3 |

The six that changed among the 12 are the ordinary and sanitized optimizer main and B1 tests and both sanitizer drivers. The encoder, B2 and corpus test pairs kept their bytes. The [first comparison](../post/second.inputs.tsv) and the [new one](second.inputs.tsv) give every digest. I checked the [per-output differences](delta.tsv) independently with `cmp` on the original files. The B1 hot code still occupied 23,603 bytes. Neither unchanged commands nor a matching hot code size establishes output parity.

## Comparing the pair on this checkout

I used the [same isolated environment](environment.txt) and [replay procedure](../reproduce.md#reproduce-the-build-evidence) with a fresh archive of `5fa706482c7a20bfcda6522cb5ef19ffd2a84f51`. [The secondary gate](second.gates.txt) waited for its 24 compiles. The [v3-2 build gate](v3-2.gates.txt) took 7.96 seconds, with compiles still outstanding. Only after `opt` and `san` had used the results did the job's gates finish at 590.28 seconds. These local times are diagnostics only.

The [12 v3-2 commands](v3-2.argv.tsv) agreed with their w1 counterparts apart from the directory in `-o`. The parent settings differed as at Mod 2. Within this checkout all [12 fingerprints](v3-2.inputs.tsv) and executable bytes agreed. I compared the actual files as well as their hashes. [3,798 dependency entries](by-target.tsv) cover 437 distinct [files](files.tsv). The [probes](probes.txt), [normalized Clang invocations](../post/effective.txt) and [other tool inputs](../post/additional.txt) also match the earlier experiment.

Both [crossed pairs](mixed.tsv) failed the inventory check. Replacing just the v3-2 job or its checkout in the later export with the earlier one also failed. All original jobs in each export ran on attempt 1. This is a real example of why an attempt number alone cannot identify a run. It is separate from changing the attempt within a run in the [job fixture](job-faults.tsv).

## Existing candidate

[Attempt 1 of 52142589755](https://github.com/buster14a/buster/actions/runs/52142589755/attempts/1) checked out this candidate in [the nine selected jobs](checkout.tsv). The [existing workflow](run.tsv) took 680 seconds to both checks. [52 jobs were allocated](jobs.tsv), 29 skipped and 4,792 runner seconds used, or 79.867 minutes. The [offline reader](../scripts/run.c) reproduced [these costs](demand.txt) and rejected [33 altered exports](job-faults.tsv).

| [Hosted job](hosted.txt) | CPU, four available | [Compile CPU seconds](cpu.tsv) |
| --- | --- | ---: |
| [w1](https://github.com/buster14a/buster/actions/runs/52142589755/job/161235155365), secondary build | EPYC 9V74 | 523.80 |
| The 12 matching names on w1 | EPYC 9V74 | 337.60 |
| The ten tests among those 12 | EPYC 9V74 | 264.23 |
| [v3-2](https://github.com/buster14a/buster/actions/runs/52142589755/job/161235155188) | EPYC 9V45 | 331.96 |
| Nine build tables, 89 entries | Multiple runners | 1,684.09 |

v3-2 finished at 17:13:52 UTC, **129 seconds before** w1's [comparison step](steps.tsv) started at 17:16:01. v3-1 finished 13 seconds after that start. w1's second build took 148.23 wall seconds. The 150-second step compared all 131 cases. Both slacks, 265 and 158 seconds, exceed the step duration. [The timing model](../timing.md) would credit 85 seconds for an assumed 65 seconds left with no overhead. This was an ordinary full candidate and supplies no measured saving.

## Reproduce the mixed pairs

Use `study` and `out` from [the first check](../reproduce.md#check-the-tables-without-a-compiler-checkout) with no previous `$out/mixed` directory. The output should be [these six records](mixed.tsv). Whole commands are sorted to allow the concurrent compiles to start in different orders. Keep the order of the arguments and dependency paths within each target.

```sh
(
    set -eu
    export LC_ALL=C
    mkdir "$out/mixed"
    cd "$study/changed"
    "$out/verify" --pair > "$out/changed.tsv"
    cmp "$out/changed.tsv" checked.tsv
    "$out/inventory" post pair
    cmp second.side.txt v3-2.side.txt
    cmp second.side.txt ../post/second.side.txt
    for job in second v3-2; do
        sort "$job.argv.tsv" > "$out/$job.sorted"
        sort "../post/$job.argv.tsv" | cmp - "$out/$job.sorted"
    done
    sha=$(awk '$1 == "commit" {print $2}' base.txt)
    "$out/run" "$sha" > "$out/changed-demand"
    cmp "$out/changed-demand" demand.txt
    cp second.inputs.tsv v3-2.inputs.tsv run.tsv jobs.tsv steps.tsv checkout.tsv "$out/mixed/"
    cd "$out/mixed"
    for src in "$study/post" "$study/changed"; do
        cp "$src/second.inputs.tsv" .
        for owner in "$study/post" "$study/changed"; do
            cp "$owner/v3-2.inputs.tsv" .
            rc=0
            "$out/inventory" post pair >stdout 2>stderr || rc=$?
            if test "$src" = "$owner"; then test "$rc" = 0; else test "$rc" = 1; fi
            printf '%s\t%s\t%d\t%s\n' "$(basename "$src")" "$(basename "$owner")" "$rc" "$(cat stdout stderr)"
        done
    done
    for file in jobs checkout; do
        awk -F '\t' -v file="$file" '
            function owner() {
                return file=="jobs" ? $10=="Other hosts / Linux x86-64 AVX2 (v3-2)" : $2=="v3-2"
            }
            NR==FNR {if(owner()){old=$0;before++} next}
            owner() {print old; after++;next}
            {print}
            END {if(before!=1||after!=1)exit 1}
        ' "$study/post/$file.tsv" "$study/changed/$file.tsv" > "$file.tsv"
        rc=0
        "$out/run" "$sha" >stdout 2>stderr || rc=$?
        test "$rc" = 1
        printf 'changed\tpost-%s\t%d\t%s\n' "$file" "$rc" "$(cat stderr)"
        cp "$study/changed/$file.tsv" .
    done
)
```

To reproduce the output comparison run these commands from `changed`. The first column identifies the target. For a compile, the third column tests the command digest. The checks above also compare the actual command lines across commits. A separate link has no preprocessor dependency list. Its last column compares the linked output.

```sh
awk -F '\t' 'BEGIN {
    OFS="\t"
    print "output","also_v3_2","same_argv","dependency_entries","changed_sources","same_dependency_digest","same_expansion","same_output"
}
FILENAME==ARGV[1] {old[$2]=$1;next}
FILENAME==ARGV[2] {
    if(!($2 in old))exit 1
    diff[FNR]=($1!=old[$2])
    next
}
FILENAME==ARGV[3] {
    if($1=="second"){
        n=split($3,refs,",")
        for(i=1;i<=n;i++)changed[$2]+=diff[refs[i]]
    }
    next
}
FILENAME==ARGV[4] {v[$1]=1;next}
FILENAME==ARGV[5] {cmd[$1]=$2;dep[$1]=$4;pp[$1]=$5;out[$1]=$6;next}
{
    if($2=="link")print $1,0,"-",0,"-","-","-",($6==out[$1])
    else {
        if(($2!=cmd[$1])||((changed[$1]>0)==(dep[$1]==$4)))exit 1
        print $1,v[$1]+0,($2==cmd[$1]),$3,changed[$1]+0,($4==dep[$1]),($5==pp[$1]),($6==out[$1])
    }
}' ../post/files.tsv files.tsv by-target.tsv v3-2.inputs.tsv ../post/second.inputs.tsv second.inputs.tsv > "$out/delta.tsv"
cmp "$out/delta.tsv" delta.tsv
```
