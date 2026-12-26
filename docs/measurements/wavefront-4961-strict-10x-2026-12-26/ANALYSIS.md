# Reconstructing the results

Use a **new disposable checkout**. The project compilers and experiment code are under [BUILD.md](BUILD.md). Recomputing statistics on the supplied data requires no access to the measurement machine. Repeating measurements does require access to that particular 9700X and its shared lock. Every reported speed comes from that host.

## Independent checks

1. Recover the paths in [ARCHIVED.tsv](ARCHIVED.tsv) at the named Git objects using the listed commands. The record never contains input archives, toolchain executables or compiler build directories. Check the files against `SHA256SUMS` from the directory of this record. Keep an unmodified copy to compare with the generated results.
2. Build the [statistics and measurement tools](BUILD.md#rebuild-independent-overlays) in a second copy called `experiment` with a checkout of the pinned source alongside. To regenerate the static binary sizes, also rebuild the drivers, placements and symbol checks there. For operand accounting rebuild the instruction maps at pad zero in [Dynamic traffic maps](BUILD.md#dynamic-traffic-maps). Check the generated maps and the instrumented binary hashes. The analysis uses the maps of the original instructions, never those of the measuring instructions.
3. Keep the original `data` directory in `experiment`. Use a fresh empty `tables` directory. Run these commands from `experiment`. Only the input files are read from the record. The expanded trace files contain site number and count. The first field of a combined trace identifies the mode and project. The tool summing child counts also checks the expected number of processes.

```bash
for f in data/*.xz; do
    name=${f#data/counts-}
    if test "$name" != "$f"; then
        a=${name%.tsv.xz}
        xzcat "$f" | awk -v a="$a" 'BEGIN{FS="\t"}{path="data/trc." a "." $1; print substr($0,length($1)+2) > path}'
    else
        xzcat "$f" >"${f%.xz}"
    fi
done
```

4. The following rebuilds the analytical tables. It is possible to reproduce a single elapsed comparison with just `bin/compare` and the corresponding `.pair` file. No disassembler, stage clocks or processor model are involved in that step. Regenerating the full model requires the preceding tables. For a partial run without the TinyCC foil, omit `bin/contrast` and its table. If re-running from scratch with a different header installation, start with the per-TU work and output checks. Do not mix reference denominators from one installation with observations from another.

```bash
set -euo pipefail
export LC_ALL=C
mkdir -p tables
cmp data/{strict,cold}.work
cmp data/{strict,sealed}.work
for f in strict cold sealed; do
    awk '$1=="object" { print $4,$5,$6 }' data/$f.hashes | sort -u > tables/$f.keys
    test "$(wc -l <tables/$f.keys)" -eq 1589
done
cmp tables/{strict,cold}.keys
cmp tables/{strict,sealed}.keys
bin/budget
bin/deeper
bin/dram
bin/profile
bin/attribution phases
bin/traffic
bin/iosummary sealed
if test -f data/lean.cold && test -f data/instant.cold; then
    bin/calibration lean instant
    mv tables/io.tsv tables/short.tsv
fi
bin/calibration io min near small fresh
bin/frontier
bin/elision
bin/model
bin/bottom
bin/contrast
if test -f data/batch.feed; then bin/coverage; else bin/coverage initial; fi
for item in rate seal column single bill dispatch tally stairs spelling directory pending; do
    if test -f "data/batch.$item"; then bin/reach "$item"; fi
done
drivers=()
for driver in mcstock mcdrawer mcfolio mcarch mcduet mcsleeve mcregion mcridge mcshelf mcatlas mchinge mcweave mcberth; do
    if test -f "data/$driver.pages"; then drivers+=("$driver"); fi
done
bin/pagestats "${drivers[@]}"
set --
for a in folio sleeve ledger words feed packet stripe defer plane relay ordinal frames descent quotient rank circuit guard drawer region catalog pending atlas hinge weave berth; do
    if test -f "data/trc.$a.cold.ctest220"; then set -- "$@" "$a"; fi
done
if test "$#" -gt 0; then bin/recount "$@"; fi
bin/deltas $(cd data; ls *.pmu)
for f in data/*.pair; do
    n=${f#data/}
    bin/compare "${n%.pair}" "$f"
done
set --
for n in rank circuit guard drawer sleeve ledger words feed packet stripe folio defer plane relay ordinal frames descent quotient region catalog pending atlas hinge weave berth; do
    if test -f tables/$n.cold.tsv; then set -- "$@" "$n"; fi
done
bin/contest "$@"
bin/effects
bin/reuse check
if test -f data/seq.batch.sqlite3.zst; then
    bin/reuse header >tables/reuse.tsv
    for m in batch strict cold; do
        projects="lua33 musl1336 ctest220"
        if test "$m" = batch; then projects="sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk"; fi
        for p in $projects; do
            file=data/seq.$m.$p
            if ! test -f "$file.zst"; then continue; fi
            awk '$1=="files"{if (a && a!=$8) exit 2; a=$8;n++}END{if(n!=2) exit 3}' "$file.hash"
            zstd -qd -c "$file.zst" | bin/reuse "$m" "$p" >>tables/reuse.tsv
        done
    done
fi
```

5. This last table comes from the actual executable files on the machine used to build the compilers.

```bash
LC_ALL=C
{
    printf 'path\tfile_B\ttext_B\trodata_B\tbss_B\tlbss_B\troot_B\tinit_B\teval_B\tbody_B\tlex_B\tpp_B\tencode_B\tdirective_B\twarp_B\n'
    for f in pads/{base,strict,folio,sleeve,ledger,words,feed,packet,stripe,defer,plane,relay,ordinal,frames,descent,quotient,rank,circuit,guard,drawer,region,catalog,pending,atlas,hinge,weave,berth}-0 bin/{window,inset,vault,bank,arch,duet,ridge,shelf,slot,slotall,rule,edge,join,pointer,separate,adrift}; do
        size -A "$f" >tables/sec
        nm -S --radix=d "$f" >tables/sym
        awk -v file="$f" -v len="$(stat -c%s "$f")" 'NR==FNR{sec[$1]=$2;next} NF==4{s[$4]=$2+0}
        END{OFS="\t";print file,len,sec[".text"],sec[".rodata"],sec[".bss"],sec[".lbss"]+0,s["unit_image"]+s["eng"],s["wf_engine_init_ex"]+s["wf_engine_init_unit"],s["wf_eval_expr"],s["wf_lower_function_body_fast"],s["wf_lex_tile_core"],s["wf_pp_expand_raw_to_tile"],s["wf_encode_flush"],s["wf_handle_directive"],s["wf_warp_inactive_if"]}' tables/sec tables/sym
    done
} > tables/images.tsv
```

Compare each `tables/*.tsv` against its unmodified counterpart. The C calculations use the C locale and binary64 arithmetic. The written precisions are for reproduction. They greatly exceed the effective resolution for performance conclusions.

## Reading the evidence

* [The hold index](data/holds.tsv) lists UTC timing boundaries in the exclusive shell. `commands/NAME.cmd` is the command receipt. `data/NAME.lock` starts with the load snapshot after acquisition. Identifying information for other queued sessions is omitted and this session's ephemeral tmpfs path in the lock log is shortened. Files ending in `.work`, `.paths` and the reach-specific suffixes are **untimed**. Separate files preserve the matching object digests.
* [The measurement protocol](METHOD.md) defines project, mode, byte, lexer and pp denominators and the event semantics. `main.tsv`, `strict.tsv`, `cold.tsv` and `detail.*` give the raw baseline. The [machine manifest](data/host.txt) and [input build](BUILD.md#toolchain-and-inputs) establish the system and suite. The first PMU inventory used the initial [event list](data/initial-events.h). Subsequent options in [events.h](lab/events.h) select extra events or user-only phase groups. Counter groups run separately.
* `tables/work.tsv` and `tables/metrics.tsv` anchor [limits](LIMITS.md). Use `tables/stages.tsv` for normalization, `tables/phases.tsv` for individual charges and `tables/domains.tsv` for **alternatives** that can overlap. `tables/price*`, `residual.tsv` and `scenarios.tsv` contain projections, with the control, effective width and miss cost identified in each scenario.
* `data/*.pair` contains raw elapsed comparisons and control pairs. `tables/NAME.MODE.pads.tsv` and the corresponding file without `.pads` show the hierarchy. `tables/paired.tsv` contains one row by design, mode and project. `tables/summary.tsv` separates the eight projects from the three with multiple TUs. `tables/deltas.tsv` draws on separate `.pmu` measurements and does not determine the rank. See [the results](RESULTS.md) for what survived testing.
* [Correctness](CORRECTNESS.md) includes the untimed execution and diagnostic tests. Some tests rely on the paths in the checkout. Compare a candidate with its own rebuilt baseline first. The object hashes, compiler mode, project, cut and command are part of the test identity.
