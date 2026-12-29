# Dynamic file macros in C

[Candidate 5a6682d71](https://github.com/buster14a/buster/commit/5a6682d71aa7fbe3423759027f4993ca5032643a)
· [16 gates](wf_gates.log) · [Binary hashes](binary-sha256.txt).
The local run used `wf_gates --require-qemu --arch vector --inputs "$INPUTS"`
with the [pinned compilers](../../README.md) on Linux x86-64.

The separate, unmodified module check still fails on two inherited
`wf_si_is_lazy` references under [#6818](https://github.com/buster14a/buster/issues/6818).
[Actual output](original.log) · [Comparison](trial.log) with
[#6821](https://github.com/buster14a/buster/pull/6821) applied to the table
alone. The comparison has zero findings. Keep the candidate on hold until
the unmodified check succeeds on the integrated revision.

## File and time values

[Two inputs, 960 rows](locations/locations.tsv) · [optimizer](locations/optimizer.txt)
· [source](locations/primary.c) · [outer](locations/outer.h) · [nested](locations/nested.h).
Each compiler has 192 observations. Two source files share the same text and
include the same unguarded headers twice. All four files have different
modification times. Each input runs first and second. Both a nested header
and the main file change the presumed filename. A repeated macro argument
and its stringified form agree in all 960 rows.

| Field | Buster differences against GCC 16.2.0 | Against Clang 23.1.4 | Cause |
| --- | ---: | ---: | --- |
| `__INCLUDE_LEVEL__` | 0 | 0 | Levels 0, 1, 2 and return |
| `__FILE__` | 0 | 96 | Clang includes a leading `./` on relative header names |
| `__FILE_NAME__` | 0 | 0 | Presumed basename, including virtual names |
| `__BASE_FILE__` | 96 | 0 | GCC retains the original name after main-file line remapping |
| `__TIMESTAMP__` | 96 | 0 | GCC retains file mtimes with `SOURCE_DATE_EPOCH` set. Clang and Buster use the epoch in UTC. All three use mtimes without it. |

Counts are per driver and are identical for cc, opt and strict. Fields
are compared byte for byte. The original filenames, including `./`, are
retained in the results.

## Additional cases

* [Source macros](cfile/results.tsv) cover expansion, stringification,
  line control, spelling lengths, type and predefined status. Case 11
  tests GCC's choice of base file after a line marker. Only GCC returns
  zero there. The other 15 return zero on all five configurations.
* [Small controls](pp_small/results.tsv) 2–4 pass in both modes. Cases
  1 and 5 belong to #6799 and #6800 in the compiler repository.
* [Vendor controls](pp_vendor/results.tsv) 13/16 on each Buster build
  and mode. Case 3 gives an incorrect value (#6799). Cases 11 and 16
  fail to compile (#6773 and #6800). See [baseline](../../controls/pp).
  Strict ISO diagnostic gaps for vendor forms remain separate.
* [Counter](ccounter/results.tsv) 15/16 on all three Buster configurations
  and 16/16 on each reference. Case 11 reproduces #6634.
  [Reduced cases](macrobranches/results.tsv) 2–5 return 0 on both
  Buster drivers and 1 on both references. The argument is expanded in
  an outer macro before an inner macro discards it. Case 1 discards
  it directly and case 6 uses a variadic macro. All five agree there.
  Cases 7–15 expand macros named like GNU keywords, returning values
  7–10 as expected on all five. The same observations hold on
  [ddd68523f](macrobranches/before.tsv). These cases return their
  measured values directly. A zero exit is not necessarily a pass.

## Reproduction

Set `NEW` to the directory containing the two drivers built from the
candidate, `ORACLE` to GCC 16.2.0 and put Clang 23.1.4 first on PATH.
Use the following Bash commands in a clean copy of `locations`.

```bash
set -euo pipefail
export LC_ALL=C TZ=UTC0
cp primary.c second.c
touch -d @1590000001 primary.c
touch -d @1600000002 second.c
touch -d @1610000003 outer.h
touch -d @1620000004 nested.h
printf 'epoch\tmode\tbatch\tdriver\tinput\tspot\tlevel\tfile\tname\tbase\ttime\tdup\tquoted\n' > locations.tsv
for epoch in unset 946684800; do
    if [[ $epoch == unset ]]; then unset SOURCE_DATE_EPOCH; else export SOURCE_DATE_EPOCH=$epoch; fi
    for mode in c17 gnu17; do
        flags=("-std=$mode")
        if [[ $mode == c17 ]]; then flags+=(-pedantic-errors); fi
        for batch in forward reverse; do
            sources=(primary.c second.c)
            if [[ $batch == reverse ]]; then sources=(second.c primary.c); fi
            for tag in gcc clang cc opt strict; do
                case "$tag" in
                    gcc) args=("$ORACLE" -O2) ;;
                    clang) args=(clang -O2) ;;
                    cc) args=("$NEW/buster-cc") ;;
                    opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
                    strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
                esac
                key=$epoch.$mode.$batch.$tag
                "${args[@]}" "${flags[@]}" -c "${sources[@]}" > "$key.log" 2>&1
                for unit in primary second; do
                    mv "$unit.o" "$key.$unit.o"
                    clang -no-pie "$key.$unit.o" -o sample
                    timeout 5 ./sample | awk -v pre="$epoch\t$mode\t$batch\t$tag\t$unit" '{print pre "\t" $0}' >>locations.tsv
                done
            done
        done
    done
done
wc -l locations.tsv
awk -F '\t' 'NR>1 {
  i = ++n[$4]
  for (j=7;j<=13;j++) {
    if ($4=="gcc") gcc[i,j]=$j
    if ($4=="clang") clang[i,j]=$j
    if ($4=="cc" || $4=="opt" || $4=="strict") {
      g[$4,j]+=($j!=gcc[i,j])
      c[$4,j]+=($j!=clang[i,j])
    }
  }
  if ($11!=$12 || $13!="\"" $11 "\"") exit 2
} END {for(t in n){if(n[t]!=192)exit 3
  if (t=="gcc" || t=="clang")continue
  for(j=7;j<=13;j++) print t,j,g[t,j],c[t,j]
}}' locations.tsv | sort
```

For each other folder run the block below from a fresh copy. To repeat
the baseline measurement in `macrobranches`, point `NEW` to ddd68523f.

```bash
case "${PWD##*/}" in
    pp_vendor) SRC=pp_vendor.c; LAST=16; MODES="c17 gnu17" ;;
    pp_small) SRC=pp_small.c; LAST=5; MODES="c17 gnu17" ;;
    cfile) SRC=cfile.c; LAST=16; MODES=gnu17 ;;
    ccounter) SRC=ccounter.c; LAST=16; MODES=gnu17 ;;
    macrobranches) SRC=macrobranches.c; LAST=15; MODES=gnu17 ;;
    *) exit 2 ;;
esac
TAGS="gcc clang cc opt strict"
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
                link=0
                clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
                if [[ "$link" = 0 ]]; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```
