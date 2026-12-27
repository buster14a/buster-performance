# Checking the evidence

Start with [the result](README.md) and [the historical timing calculation](timing.md). The commands here run from this directory. The programs are small single-purpose checks on these pinned snapshots. They neither read live CI state nor grant permission to skip jobs.

## Check the tables without a compiler checkout

Use a C17 compiler and OpenSSL's development package. Review the sources, set `phase` to `pre` for the older snapshot or `post` for Mod 2 and use an empty private output directory. This check parses data only. It never executes a command from a table.

```sh
set -eu
out=$(mktemp -d)
study=$PWD
phase=post
for program in inventory attempt run windows; do
    cc -std=c17 -O2 -Wall -Wextra -Werror "scripts/$program.c" -o "$out/$program"
done
cc -std=c17 -O2 -Wall -Wextra -Werror scripts/verify.c -lcrypto -o "$out/verify"
"$out/attempt" > "$out/attempt.txt"
cmp "$out/attempt.txt" attempt.txt
"$out/windows" < history.tsv > "$out/sensitivity.tsv"
cmp "$out/sensitivity.tsv" sensitivity.tsv
"$out/windows" w1-cpu.tsv < history.tsv > "$out/observed.tsv"
cmp "$out/observed.tsv" observed.tsv
"$out/windows" --bounds w1-cpu.tsv < history.tsv > "$out/bounds.tsv"
cmp "$out/bounds.tsv" bounds.tsv
cd "$phase"
"$out/verify" > "$out/checked.tsv"
cmp "$out/checked.tsv" checked.tsv
"$out/inventory" "$phase" pair
"$out/inventory" "$phase" baseline > "$out/baseline.tsv"
"$out/inventory" "$phase" all > "$out/ownership.tsv"
cmp "$out/baseline.tsv" baseline.tsv
cmp "$out/ownership.tsv" ownership.tsv
head -28 baseline.tsv | cut -f1,3-11 > "$out/selection"
cut -f1,3-11 targets.tsv | cmp - "$out/selection"
cmp second.side.txt v3-2.side.txt
cmp second.side.txt shadow.side.txt
cat shadow.inputs.tsv v3-2.inputs.tsv | LC_ALL=C sort | cmp - second.inputs.tsv
cmp full.txt subset.txt
tail -n +2 cases.tsv > "$out/case-rows"
sha256sum "$out/case-rows" | cut -d' ' -f1 > "$out/case-digest"
for file in v3 rehearsal; do
    awk -v file="$file.tsv" '$2 == file {print $1}' cases.txt | cmp - "$out/case-digest"
done
cut -f1 "$out/case-rows" | LC_ALL=C sort | sha256sum | cut -d' ' -f1 > "$out/case-labels"
awk '$1 == "baseline" {print $2}' driver-controls.txt | cmp - "$out/case-labels"
"$out/run" "$(awk '$1 == "commit" {print $2}' base.txt)" > "$out/demand.txt"
cmp "$out/demand.txt" demand.txt
cd ..
cmp post/targets.tsv after/targets.tsv
cmp post/targets.tsv changed/targets.tsv
cmp after/tests.tsv changed/tests.tsv
cut -f1-4 post/tests.tsv > "$out/related-bindings"
cut -f1-4 after/tests.tsv | cmp - "$out/related-bindings"
cut -f1,3 post/related.tsv > "$out/related-steps"
cut -f1,3 after/related.tsv | cmp - "$out/related-steps"
(
    cd changed
    "$out/verify" --pair > "$out/changed.tsv"
    cmp "$out/changed.tsv" checked.tsv
    "$out/inventory" post pair
    cmp second.side.txt v3-2.side.txt
    "$out/run" "$(awk '$1 == "commit" {print $2}' base.txt)" > "$out/changed.txt"
    cmp "$out/changed.txt" demand.txt
)
(
    cd after
    "$out/run" "$(awk '$1 == "commit" {print $2}' base.txt)" > "$out/after.txt"
    cmp "$out/after.txt" demand.txt
)
for p in pr pr/receipt; do
    (
        cd "$p"
        "$out/run" "$(awk '$1 == "commit" {print $2}' base.txt)" \
            "$(awk '$1 == "parents" {print $3}' base.txt)" > "$out/pr.txt"
        cmp "$out/pr.txt" demand.txt
        awk '$1 == "tree" {print $2}' base.txt > "$out/pr.tree"
        awk '$1 == "tree" {print $2}' "$study/post/base.txt" | cmp - "$out/pr.tree"
    )
done
```

`targets.tsv` is the selector's prediction, with all its build users. `baseline.tsv` comes from observed compiler outputs, with the three separate static links at the end. `ownership.tsv` adds the rehearsal and the designated owner of each secondary output. The assertable sets in [inventory.c](scripts/inventory.c) are independent of the runner. They reject changed membership or unequal overlapping manifests within a host tier. The vector and v3 sets are intentionally separate. [verify.c](scripts/verify.c) reconstructs the hashes from the captured arguments and file dictionary. It separately requires the exact input object, entry point, static option and two wrap flags of each link. It checks the arguments for every generated host probe, the three B2 dependency commands where applicable and the resource query. This checks internal consistency. The trace includes the resource query on every selected row except the standalone secondary build and its rehearsal. A new compile is needed to reproduce the reported contents. None of these tools authenticates the data source.

The [newer code example](changed/README.md) runs only the secondary and v3-2 builds. `verify --pair` restricts the expected command and dependency inputs to those two rows and rejects references to any other row. `inventory post pair` independently requires the 24 compiles, three links and matching manifests of the 12 overlapping compiles. See the example for the mixed-revision controls.

I replayed the preprocessing and file-hash reader on all 22 retained local traces after making its short-read handling explicit. I compared the complete input and dependency tables with the originals and expanded the file dictionary back to the dependency records. All matched. Across the [pre-move](pre/checked.tsv), [Mod 2](post/checked.tsv) and [changed source](changed/checked.tsv) tables this covers 238 compile entries, 43 links and 68,618 dependency entries. These counts include the rehearsals and repeated inputs. This recheck reads the retained build outputs and reruns preprocessing. It does not rebuild or retest an executable.

I also checked the standalone readers under Clang 23.1.4 with `-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`. The attempt checks and summary, demand, inventory and verification comparisons passed. Clang's `--analyze` reported no findings on the final `attempt.c`, `inventory.c`, `run.c`, `verify.c`, `windows.c`, `inputs.c` and `fault.c`.

### Find the actual commands for a slot

[The line index](post/matches.tsv) lists all 24 of w1's secondary compiles. The last five columns are **one-based line numbers** in the respective `ITEM.argv.tsv` files. A dash means that shard has no such compile. Read the CPU column as an observation from w1's hosted table. The line numbers, source and dependencies come from the local trace. The following cross-check compares the ordered argument fields directly and joins the records by output and slot. The verifier above checks the two distinct parent settings, output roots and input digests.

```sh
(
    cd "$phase"
    awk -F '\t' 'BEGIN {OFS="\t"}
        FILENAME=="second.inputs.tsv" {dep[$1]=$3; next}
        FILENAME=="cpu.tsv" {cpu[$1]=$4; next}
        FILENAME~/[.]argv[.]tsv$/ {
            item=FILENAME
            sub(/[.]argv[.]tsv$/,"",item)
            for (i=6;i<NF;i++) if ($i=="-o" && $(i-1)~/[.]c$/) {
                name=$(i+1)
                sub(/^.*\//,"",name)
                if (!(name in dep)) continue
                args=$1 FS $4
                for (j=5;j<=NF;j++) args=args FS (j==i+1 ? name : $j)
                if (line[name,item]) exit 1
                line[name,item]=FNR
                if (item=="second") {
                    base[name]=args
                    src[name]=$(i-1)
                    sub(/^\/home\/runner\/work\/buster\/buster\//,"",src[name])
                } else if (args!=base[name]) exit 1
            }
            next
        }
        FNR==1 {
            print "slot","output","source","dependencies","w1_cpu_s","second","v3-1","v3-2","v3-3","v3-4"
            next
        }
        $1!="link" && $4 {
            n=$2
            if (!line[n,"second"] || !dep[n] || !(cpu[$1]>0)) exit 1
            row=$1 OFS n OFS src[n] OFS dep[n] OFS cpu[$1] OFS line[n,"second"]
            for (i=1;i<=4;i++) {
                k=line[n,"v3-" i]
                if ((k!=0) != $(4+i)) exit 1
                row=row OFS (k ? k : "-")
            }
            print row
            count++
        }
        END {if (count!=24) exit 1}
    ' second.inputs.tsv cpu.tsv second.argv.tsv v3-1.argv.tsv v3-2.argv.tsv \
        v3-3.argv.tsv v3-4.argv.tsv baseline.tsv > "$out/matches.tsv"
    cmp "$out/matches.tsv" matches.tsv
)
```

On the two sets of *primary* jobs (w1, w2, m1 and t1 versus v3-1 to v3-4), the output paths already agree. Compare the last column of [the cross-tier table](post/tier-overlap.tsv) directly with `argv[0]` and all arguments **without any normalization**. The second column also binds the effective tier, so it must differ across tiers. For the other columns join the distinct non-link records of each tier's `*.inputs.tsv` by basename. Equal bytes alone give no cross-tier credit.

```sh
(
    cd "$phase"
    export LC_ALL=C
    awk -F '\t' '
        FILENAME=="tier-overlap.tsv" && FNR>1 {expected[$1]=$7; next}
        FILENAME!="tier-overlap.tsv" {
            t=$4
            for (i=6;i<NF;i++) if ($i=="-o" && $(i-1)~/[.]c$/) {
                n=$(i+1)
                sub(/^.*\//,"",n)
                args=$5
                for (j=6;j<=NF;j++) args=args FS $j
                if ((n,t) in seen && seen[n,t]!=args) exit 1
                seen[n,t]=args
            }
        }
        END {
            for (n in expected) {
                if (!((n,"zen5") in seen) || !((n,"v3") in seen)) exit 1
                if ((seen[n,"zen5"]==seen[n,"v3"]) != expected[n]) exit 1
                count++
            }
            if (count!=26) exit 1
        }
    ' tier-overlap.tsv w1.argv.tsv w2.argv.tsv m1.argv.tsv t1.argv.tsv \
        v3-1.argv.tsv v3-2.argv.tsv v3-3.argv.tsv v3-4.argv.tsv
)
```

### Gates and inventory

In the pinned `inventory.txt` take every ID with a `today` entry for `wf_gates` or `hosts.yml` and those with a `drawn.yml` entry under `compiler/`, `hosts/`, `ci/sanitizer` or `ci/vector`. In source order, list **every** `today` entry for the selected IDs, including the other ways of showing the same ID. Preserve the owner, text and line number. Group `wf_gates --fixture` under `self`, which invokes those suites. The existing inventory check also verifies both directions between the source and its tests.

The pre-move snapshot has 73 such IDs with 89 bindings. Mod 2 has 73 with **90**. The added binding under `ci/sanitizer-detectors` names `src/samples/tools/ci/sanitizers`. Check the probe source used by `sanitizers probe` and the vector probe run from the vector draw fixture. Neither is a workflow step name.

For `gates.tsv` read completed `==> GATE [name]` lines in the local receipts. Use 1 for a passed gate, 0 for an unselected gate and −1 for a failed gate. Require a successful final status to credit the job. At Mod 2, the vector w2 build and `opt` passed but `san` timed out. Its fourth run supplies the trace and input table. Those files describe the finished compiles. They confer no test credit. It does not imply, for example, that every `build` does every glibc or startup check. The checks apply to its particular outputs. Use the slot and side-check evidence as well. For `related.tsv` join each workflow entry in `tests.tsv` to steps with exactly its name on completed, allocated successful jobs. Use the parent job to distinguish the test row (`hosted-correctness.yml`), Wavefront and fuzz rows (`drawn.yml`), AVX2 jobs (`hosts.yml`) and analyzer (`9700x.yml`). Count success and skip separately. The table includes unassigned draw candidates. Its conditional skips do not authorize a selected holder to skip any required step.

### Input formats

* Each line in `ITEM.argv.tsv` has working directory, `BUSTER_HOST_ARCH`, `BUSTER_SANITIZER`, `BUSTER_WF_HOST_TIER` and then one column per actual Clang argument starting at `argv[0]`. `(unset)` means absent. Order within a command matters. Independent children can start in any order. The v3-5 line comes from its own shell command, outside the gate trace.
* `ITEM.inputs.tsv` has output basename, command SHA-256, dependency count, dependency SHA-256, preprocessed SHA-256 and complete output SHA-256. A link has `link 0 - -` between the name and final hash. Its object, ordered link arguments, final executable and post-link checks are accounted for separately.
* For the command hash feed working directory, effective tier and every argument in order, terminating **each** field with one NUL. Only the single path after `-o` becomes its basename. The two parent settings stay visible and are checked by role. These exports test the effects of those specific differences. No environment difference is generally safe to ignore.
* `files.tsv` lists content SHA-256 and absolute path. Sort by path in the C locale. Reject malformed hashes, duplicate paths and entries never referenced by a compile. `by-target.tsv` gives row, basename and **one-based** indices into that dictionary in the order Clang emitted dependencies. For the dependency hash feed path, NUL, lowercase hexadecimal file hash, NUL, for each index. This is a dependency closure. The expanded bytes check include effects and macro choices separately.
* `effective.txt` records Clang's `-###` rendering for the 12 pairs. Both renderings matched after normalizing the six random hexadecimal digits in the temporary object name and the secondary output directory in `-dumpdir` and the linker's `-o`. Each temporary was the same object at compiler output and linker input. `effective.tsv` hashes each rendering including final newlines and excluding the `===` marker. `environment.txt` and `additional.txt` record resolved tools, startup files, libraries, sanitizer runtimes and ignorelists. These are local files. The hosted runner image version alone cannot establish their contents.
* `cases.tsv` records the case, exit status, then lengths and SHA-256 values of source, stdout, stderr and optional object. A dash means not applicable. A zero and the empty digest represent a real empty stream. The hashes in `cases.txt` cover the rows without the header, independently for the complete and rehearsed AVX2 sides.

## Follow the dependency paths across Mod 2

This check compares two completed observations. Each one needs its own build. For the [12 common targets](across.tsv), join `pre/v3-2.inputs.tsv` to `post/v3-2.inputs.tsv` by output name, changing just `buster-wf-opt-san` to `buster-opt-san`. Compare the command, dependency, preprocessed and executable hashes without modifying them. All four hashes changed for every target.

The [path table](moved.tsv) uses `map_place` from the [pinned migration tool](mod2.txt). Set `checkout` to the absolute path of the exported Mod 2 source. Run from this directory with the private `out` above. The filter only reads relative paths.

```sh
export LC_ALL=C
tool="$checkout/src/buster/tools/ci/restructure"
(cd "$checkout" && sha256sum -c "$study/mod2.txt")
clang -std=c17 -O2 -Wall -Wextra -Werror -Dmain=original_main \
    -include "$tool.c" scripts/places.c -o "$out/places"
cut -f1 moved.tsv | tail -n +2 > "$out/old"
"$out/places" "$tool.map" < "$out/old" > "$out/paths"
cut -f1,2 moved.tsv | tail -n +2 | cmp - "$out/paths"
for p in pre post; do
    awk -F '\t' 'BEGIN {OFS="\t"}
        NR==FNR {path[NR]=$2; hash[NR]=$1; next}
        $1=="v3-2" {n=split($3,idx,","); for (i=1;i<=n;i++) print $2,i,path[idx[i]],hash[idx[i]]}
    ' "$p/files.tsv" "$p/by-target.tsv" | sort > "$out/$p.deps"
done
awk -F '\t' 'BEGIN {OFS="\t"; r="/home/runner/work/buster/buster/"}
    NR==FNR {if (FNR>1) to[r $1]=r $2; next}
    $1=="buster-wf-opt-san" {$1="buster-opt-san"}
    {print $1,$2,($3 in to) ? to[$3] : $3,$4}
' moved.tsv "$out/pre.deps" | sort > "$out/before"
paste "$out/before" "$out/post.deps" > "$out/both"
awk -F '\t' 'BEGIN {r="/home/runner/work/buster/buster/"}
    NR==FNR {if (FNR>1) same[r $2]=$3; next}
    NF!=8 || $1!=$5 || $2!=$6 || $3!=$7 {exit 1}
    $3 in same {seen[$3]=1; if (($4==$8)!=same[$3]) exit 1; next}
    index($3,r)==1 || $4!=$8 {exit 1}
    END {if (FNR!=3798 || length(seen)!=94) exit 1}
' moved.tsv "$out/both"
```

Independently join the old and new paths to `files.tsv` by absolute path and compare the two file hashes to get `same-bytes`. Count `moved` for a path change and `changed` for unequal contents, once per dependency occurrence on a target. To compare the commands across the move, replace the exact main source path using `moved.tsv` and the one renamed output. All ten test invocations additionally lose `-I/home/runner/work/buster/buster/tools/wavefront`. No such flag was present on the two sanitizer drivers. The other fields agree in order. Never apply these substitutions when deciding whether two compiles within a run match.

### Check the fuzzer seeds across the move

Use `checkout`, `tool` and the compiled `places` above and set `before` to the absolute path of the pre-move export. The two trees have simple paths without newlines or spaces. Keep the original C-locale order. Under these pins removing the one path outside the selection is sufficient to recover the new order. Record the zero-based indices passed to `seed-$n` and both content hashes when a file changed or left the search. Check the two byte totals against the [job logs](seeds.txt).

```sh
export LC_ALL=C
(cd "$before" && find tests/wavefront -type f \( -name '*.c' -o -name '*.h' \) | sort) > "$out/pre.paths"
(cd "$checkout" && find src/samples/compiler -type f \( -name '*.c' -o -name '*.h' \) | sort) > "$out/post.paths"
"$out/places" "$tool.map" < "$out/pre.paths" > "$out/map"
cut -f2 "$out/map" > "$out/mapped.paths"
grep '^src/samples/compiler/' "$out/mapped.paths" | cmp - "$out/post.paths"
test "$(wc -l < "$out/pre.paths")" = 812
test "$(wc -l < "$out/post.paths")" = 811
(cd "$before" && xargs -d '\n' sha256sum < "$out/pre.paths") > "$out/pre.hash"
(cd "$checkout" && xargs -d '\n' sha256sum < "$out/mapped.paths") > "$out/mapped.hash"
paste "$out/pre.hash" "$out/mapped.hash" | awk 'BEGIN {
    OFS="\t"; print "old_index","new_index","old_path","mapped_path","old_sha256","mapped_sha256"
}
NF!=4 {exit 1}
{
    selected=index($4,"src/samples/compiler/")==1
    if ($1!=$3 || !selected) print NR-1,(selected ? n+0 : "-"),$2,$4,$1,$3
    n+=selected
}
END {if (NR!=812 || n!=811) exit 1}' > "$out/seed-changes.tsv"
cmp "$out/seed-changes.tsv" seed-changes.tsv
(cd "$before" && xargs -d '\n' stat -c %s < "$out/pre.paths") | awk '{n+=$1} END{print n}'
(cd "$checkout" && xargs -d '\n' stat -c %s < "$out/post.paths") | awk '{n+=$1} END{print n}'
```

Match the post-move seed digest, then check a missing entry, a repeat replacing a different seed, swapped order, a renamed input and a changed content hash. Only the first change reduces the count. The columns in [the results](seed-faults.tsv) are the mutation, the status comparing to the expected digest, the number of paths and the resulting digest. The file names start at `./` inside the sample root.

```sh
(
    cd "$checkout/src/samples/compiler"
    find . -type f \( -name '*.c' -o -name '*.h' \) -print0 | LC_ALL=C sort -z | xargs -0 sha256sum
) > "$out/seeds"
test "$(wc -l < "$out/seeds")" = 811
sha256sum "$out/seeds" | cut -d' ' -f1 > "$out/good"
awk '$2=="seeds"{print $1}' post/v3-5.build.txt | cmp - "$out/good"
{
    for change in baseline missing repeat order name content; do
        awk -v mode="$change" '
            NR==1 {first=$0}
            NR==1 && mode=="missing" {next}
            NR==2 && mode=="repeat" {$0=first}
            NR==1 && mode=="order" {next}
            NR==2 && mode=="order" {print; print first; next}
            NR==1 && mode=="name" {sub(/[.]c$/, ".renamed.c")}
            NR==1 && mode=="content" {$0=(substr($0,1,1)=="1" ? "2" : "1") substr($0,2)}
            {print}
        ' "$out/seeds" > "$out/variant"
        sha256sum "$out/variant" | cut -d' ' -f1 > "$out/actual"
        status=0
        cmp -s "$out/good" "$out/actual" || status=$?
        if [ "$change" = baseline ]; then test "$status" = 0; else test "$status" = 1; fi
        printf '%s\t%s\t%s\t%s\n' "$change" "$status" "$(wc -l < "$out/variant")" "$(cat "$out/actual")"
    done
} > "$out/seed-faults.tsv"
cmp "$out/seed-faults.tsv" seed-faults.tsv
```

## Reproduce the build evidence

Use an isolated Linux x86-64 AVX-512 machine supporting the vector flags in `environment.txt`. This replay used an EPYC 9V74, Debian 13.6, GNU ld 2.44, Clang and LLD 23.1.4, QEMU 10.0.13, Csmith, gcc, CMake 4.4.3, Ninja 1.13.2, and the required RAD graphics development headers. The build jobs used clean network-isolated namespaces. Start with a read-only `git archive` of the exact `commit` in `base.txt` at `/home/runner/work/buster/buster`. Verify its tree and the source hashes from there. Paths for the last manifest entries are relative to the extracted `corpus`. Use an empty writable `build` and temporary and output trees for each item. Supply the verified hosted toolchain and a prefilled pinned input cache. Share no previous executable or object output.

The shell examples use `study` for the absolute record directory, `out` for private tools outside the export and `runner` for the gates source path given in `base.txt`. In the export, compile the selector and recorder as follows. Also build the ordinary comparison, gates and `fetch-pinned` tools using the flags in the corresponding workflows. The latter uses `-fno-strict-aliasing`.

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror -Dmain=wf_original_main \
    -include "$runner" "$study/scripts/targets.c" -o "$out/targets"
"$out/targets" > "$out/targets.tsv"
clang -std=c17 -O2 -Wall -Wextra -Werror -include "$runner" \
    "$study/scripts/trace.c" -Wl,--wrap=execvp,--wrap=main -o "$out/trace"
clang -std=c17 -O2 -Wall -Wextra -Werror "$study/scripts/inputs.c" -lcrypto -o "$out/inputs"
```

Set `RUNNER_TEMP=/home/runner/work/_temp`, `BUSTER_HOSTED_LLVM_LIBRARIES=0`, `BUSTER_HOSTED_SET=wavefront`, `BUSTER_CI_CACHE=$RUNNER_TEMP/hosted-offline/ci`, `BUSTER_CI_OFFLINE=1`. Select `$RUNNER_TEMP/buster-hosted-tools/llvm-23.1.4/bin/clang` and its matching resource directory. Use `fetch-pinned wavefront "$RUNNER_TEMP/wavefront-inputs"`. The pinned checkout supplies build scripts, host flags, drivers, test fixtures and their reviewed expected results. The input bundle supplies SQLite, musl, c-testsuite, Lua and RAD. Use the same verified bytes for all items of that revision.

| Item | Selection and architecture | Environment `ARCH / SANITIZER` | QEMU required |
| --- | --- | --- | --- |
| w1 | `--except opt,san --arch vector` | vector / unset | yes |
| second | `--only build --arch v3 --linker clang` | vector / unset | yes |
| w2 | `--only build,opt,san --arch vector` | vector / unset | yes |
| m1 | `--only msan,equiv --arch vector` | vector / memory | no |
| t1 | `--only tsan,csmith,number,gen --arch vector` | vector / thread | no |
| v3-1 | `--except opt,san --arch v3 --linker clang` | v3 / none | yes |
| v3-2 | `--only build,opt,san --arch v3 --linker clang` | v3 / none | yes |
| v3-3 | `--only msan,equiv --arch v3 --linker clang` | v3 / memory | yes |
| v3-4 | `--only tsan,csmith,number,gen --arch v3 --linker clang` | v3 / thread | yes |

Use `BUSTER_HOST_ARCH` and `BUSTER_SANITIZER` for the environment column. On memory and thread rows use `sanitizers configure`, `probe`, the resulting environment and the final `audit`, including child reports. Use the same procedure with `address` for v3-5. The rehearsal uses the secondary settings. Keep temporary outputs to inspect them, including on rows that normally clean them on success. `tmp` is `/dev/shm/wf_gates` except for the secondary build or rehearsal, which use `/dev/shm/wf_gates_v3`. For example, with the secondary settings and an empty log directory, run the following in a fresh namespace.

```sh
export BUSTER_HOST_ARCH=vector
unset BUSTER_SANITIZER
export BUSTER_TRACE="$log/argv.tsv" BUSTER_TRACE_CLANG="$(command -v clang)"
: > "$BUSTER_TRACE"
tmp=/dev/shm/wf_gates_v3
"$out/trace" --only build --arch v3 --linker clang --inputs "$RUNNER_TEMP/wavefront-inputs" \
    --clang "$BUSTER_TRACE_CLANG" --tmp "$tmp" --keep-tmp --require-qemu > "$log/gates.txt" 2>&1
"$out/inputs" "$tmp" "$BUSTER_TRACE" "$log/deps.tsv" > "$log/inputs.unsorted"
LC_ALL=C sort "$log/inputs.unsorted" > "$log/inputs.tsv"
```

[trace.c](scripts/trace.c) observes `execvp` in the build phase and excludes fixture subprocesses. It still executes every command. Check exit status, the final build table and the whole run before accepting the trace. The pre-move captures of the secondary and v3-2 jobs used the same recorder before the fixture filter was added. Neither ran fixture children in its build trace. The failed initial pre-move setup with missing X11 linker names supplied no accepted gate results. After provisioning those libraries the clean w1 build passed. A standalone invocation of the layer test in the corrected environment supplied w1's layer evidence.

**Only feed [inputs.c](scripts/inputs.c) a trusted trace just made locally.** It runs the compiler. For each compile it restores the three recorded settings, redirects the output to a temporary file and appends `-E -Qunused-arguments -MD -MF /tmp/local-6507.d -MT deps`. It hashes the dependency files, expanded output and original build output. Use isolated temporary directories and unmodified inputs. The simple dependency parser assumes the absolute unescaped paths of these snapshots. Form the file dictionary by sorting unique hash and path pairs by path in the C locale. Reject any path with multiple hashes. Replace each target's sequence of pairs with the corresponding indices. Expand it back and compare the result with each original `deps.tsv`.

For the 12 pairs also run their original arguments with `-###` in the same environment. Compare raw outputs with `cmp`. Compare the host probes and B2 dependency files in `ITEM.side.txt`, and both sets of QEMU checks, including explicit tier requests, against `startup.txt`. Compile and run the reference, emulation and main objects in the vector-layer steps in both workflows. Only w1 requires AVX-512 explicitly. For v3-5 the local replay built the distinct fuzzer, checked `-help=1` and the detector policy. For its seed digest, from the workflow's fixture root, use `find . -type f \( -name '*.c' -o -name '*.h' \) -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum`. The actual campaign, crash proof, replay and retention results are from the pinned candidate.

### Verify the vector timeouts

Use the `out` directory from the first check. These commands verify the failed gate receipts, compare the invocations as whole lines and check the recorded hashes. Retaining those failures matters even when the binaries agree.

```sh
(
    cd post
    export LC_ALL=C
    sort w2.argv.tsv > "$out/vector.sorted"
    awk -F '\t' '{print $6 "  " $1}' w2.inputs.tsv | cmp - w2-timeouts.sha256
    cmp w2.inputs.tsv w2-timeout4.inputs.tsv
    for log in w2-timeout*.txt; do
        sort "${log%.txt}.argv.tsv" | cmp - "$out/vector.sorted"
        grep -q '^==> GATE \[opt\]: PASS' "$log"
        grep -q 'ran out of time after 120 s.*wf_opt_b2_test_san --exec --inputs 40' "$log"
        grep -q '^==> GATE \[san\]: FAIL' "$log"
        grep -q '^=== WAVEFRONT GATES: FAILED' "$log"
    done
    for log in w2-isolated-*.txt; do
        grep -xq 'exit 124' "$log"
    done
    grep -xq 'exit 0' w2-isolated.txt
    grep -xq 'diagnostic elapsed 123172 ms' w2-isolated.txt
)
```

For the isolated diagnostics use the unchanged vector executable from the same pin and working directory `/dev/shm/wf_gates`. Set `BUSTER_HOST_ARCH=vector`, `BUSTER_WF_HOST_TIER=zen5`, `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1` and `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`. Run `taskset --cpu-list "$cpus" timeout -s ALRM -k 2 120 /dev/shm/wf_gates/wf_opt_b2_test_san --exec --inputs 40`. The logs for CPUs `0-4`, `0,1,3,4` and `1-4` report GNU timeout's status 124. I also ran that child on `0,1,3,4` without the standalone timer to see whether it would report a mismatch or sanitizer finding. None of these diagnostics qualifies a gate. Timing depends on the machine and other load.

For the separate sanitizer check, copy just the 12 outputs of the fourth job into an empty `/dev/shm/wf_gates` on tmpfs in the same pinned environment. Compare them with `post/w2-timeouts.sha256` before and after the test. Use the original `wf_gates` with the w2 configuration above, `--only san` instead of `--only build,opt,san`, `--keep-tmp` and `taskset --cpu-list 0,1,3,4`. The [existing gate selection](https://github.com/buster14a/buster/blob/afae25a2cfdcaa8aee6354ef988c7c01085ee021/src/tests/compiler/gates.c#L7040-L7053) skips the automatic build when all needed programs are present. Check the log for `san` alone and a success at the end. Save `san_opt_b2_test.log`, `san_opt_corpus_test.log` and `san_opt_enc_test.log` with the verdict. The B2 fault test reuses the earlier B2 log name.

### Check the optimization-level difference

For [the preprocessing control](post/optimization.tsv), select the encoder and B2 sanitizer command lines from the local w2 and v3-2 traces. Preserve the environment. For each of the four commands use `-O0` and `-O1` in place of its original optimization level, direct `-o` to a temporary file and append `-E -dM -MD -MF /tmp/deps -MT deps -Qunused-arguments`. This changes preprocessing only. No binary or gate uses a substituted optimization level.

Count the two defined macros `__OPTIMIZE__` and `__USE_EXTERN_INLINES` and the two header names ending in `/bits/stdio.h` and `/bits/stdlib-bsearch.h`. For `path_sha256` hash the ordered absolute paths, one per line including a final LF. Drop the leading `deps:` and line continuation markers. With the original flag, compare those paths to the actual dependency list. At each fixed flag the two tiers gave the same paths for each target. Removing just those two headers from the `-O1` sequence gave the `-O0` sequence in order.

## Rehearsal and planted failures

Run `inventory PHASE pair` against the fresh manifests, check the probe hashes and complete the full comparison **first**. Use only a disposable copy of the gates. Insert `#include "shadow.h"` after the loop filling `want`, before the build log array. In the guard before `wf_b2_checker_alone` replace `want[13]` with `(want[13] || rehearsal)`. Add the source directory and `scripts` to `-iquote`, and compile as for `trace`. Only in that process set `BUSTER_6507_REHEARSAL=offline`. [shadow.h](scripts/shadow.h) checks the selected sets before subtracting v3-2 and leaves the runner's waits and checks in place. It has no hosted evidence reader. Confirm the marker and all 12 results. Compare every retained binary and static link, and confirm the disjoint union of both sets against `second.inputs.tsv`.

Check the guard separately at each of the two exports. Compile [selector-control.c](scripts/selector-control.c) as for `targets.c` above. Run with no arguments and compare stdout to [selector-controls.txt](selector-controls.txt). This uses the real selector and includes the same disposable guard. Reverse one answer at a time from the local or owner selector. The guard must preserve the initial selection in all 54 cases, even when that selection itself has drifted and the final inventory check would fail. Also test the two ordinary gate lists, a different host, linker, output retention and QEMU setting, and no or incorrect opt-in. The local opt-in is only for the rehearsal. It could not prove an owner in CI.

Run the original `wf_host_diff --zen5-dir VECTOR --v3-dir SECOND --inputs "$RUNNER_TEMP/wavefront-inputs" --repo .` twice, substituting the rehearsal directory on the second pass. For the per-case check also build a disposable observer linked with `-lcrypto`. Include [cases.h](scripts/cases.h) immediately before `wf_hd_compare_pair`. At the end of that function, only for `ok && !check_quiet`, call `record_case(label, argv_b, cwd, rc_b, out_b, err_b, rc_b == 0 ? obj_b : NULL)`. After the increment of `cfg->tier_checks` call `record_case(names[i], av, cfg->tmp_dir, rc, out_path, err_path, NULL)`. Start each run with an empty `/results/cases.tsv`. Require the original successful verdict, all groups and distinct labels, and identical rows.

* Use an empty input directory for v3-2. Require five missing-input errors and no gate start. The standalone build itself does not consume those corpora.
* Overlay the equivalence source with `#error BUSTER_6507_UNIQUE_EQUIV`. Require its compile and build to fail in both the full and reduced secondary sets. Separately, only at include level zero, append a direct include of an empty `/results/buster6507.h` to the B2 verifier. Require the forbidden-include diagnostic in the reduced build.
* Put [fault.c](scripts/fault.c) compiled under the C driver's basename in a temporary AVX2 directory. Link the optimizer and C++ names there to the real drivers. Set `BUSTER_V3_CC` to the real C driver and `BUSTER_FAULT` to `object` or `message`. Require a byte-zero mismatch of the appropriate kind in both comparisons. The wrapper preserves the exit status.
* In an isolated namespace with an empty `/tmp/no-programs` directory, compile [require-qemu.c](scripts/require-qemu.c) with the selector command, switching only the source and output names. Run it with the absolute paths of the vector and AVX2 C executables. It starts the runner's child guard and gives the original CPU start check a search path with no programs. Both tiers must refuse the missing emulator when required. Checking the optional case too distinguishes status 77 from failure to start the shell. Compare [the expected diagnostics](post/missing-qemu.txt).
* In separate scratch directories omit the C, optimizer and C++ driver in turn from each tier. Point to the original files for the other five. Check for the missing-driver error in all six runs, then also check an empty `opt_exec` (pre) or `opt/exec` (post) fixture directory. For the C++ test use the per-case observer on a disposable fixture tree pointing to all the original inputs except `text-long.cpp`. Omit it, then expose its same contents as `text-6507.cpp`. Compare the sorted case names in each run, including multiplicity, with the original 131. The last three hashes in `driver-controls.txt` cover these lists with LF terminators in the C locale.
* Mutate copies of the input tables, command files and jobs. Include a lost or repeated probe, a changed host flag, a dropped static link, a substituted object and a different entry point. Check each failure independently, starting from the good inputs. [attempt.c](scripts/attempt.c) also exercises synthetic exact-identity records for PRs and candidates, including a complete but stale set. Its integers stand for exact identities supplied by a trusted enumerator. For each of four PR roles and nine candidate roles, exercise both full and reduced decisions. Start from complete passing controls. Remove each result, fail the job, step or result individually, remove or change its attempt, and repeat with the whole prior attempt. Restore the passing control after the mutations. Both paths require a trusted decision for the actual w1 job, attempt, holder and comparison start. For an omission the record must also show complete pages, exactly one ready owner, its job, attempt, input identity, availability and slots. Check these against the actual inventory and jobs at the end. A complete final inventory cannot replace a missing decision. In addition to the job faults, flip each of the 27 secondary slot bits in turn in each mode. For an omission the order required is `owner completion ≤ proof availability < comparison start < w1 completion`. A valid late success can still qualify the full build. A late failure rejects it. Test a reported delivery before the job finished, a late or tied delivery, and a job that finishes only after the decision. A trusted source must establish the choices, timestamps and identities independently in production. In the model `accepts` represents the final observer. It also checks the two required results. The earlier omission decision does not depend on either check already having finished.

## Hosted evidence and result readers

`required.tsv` is a read of `rules/branches/main` taken at the pre-move pin and again just after the Mod 2 landing, restricted to rule ID, source, app and required context. For each observed PR or candidate fetch `actions/runs/RUN` and all `actions/runs/RUN/jobs?filter=all` pages. Check the repository, workflow, event, SHA, total counts, unique job IDs and attempts. `run.tsv` lists run ID, workflow, event, API head SHA, attempt, creation, status, conclusion, repository ID and API total job count. `jobs.tsv` lists job ID, run, attempt, SHA, status, conclusion, whether a runner was allocated, start, end and name. `steps.tsv` retains relevant steps from allocated Wavefront candidates and AVX2 jobs with job ID, number, status, conclusion, start, end and name. `hosted.txt` extracts the platform, gate, detector, comparison and CPU lines from matching job logs. `checkout.tsv` records job ID, role, last checkout timestamp to whole seconds and tested SHA. In each relevant job log find the result of every checkout’s `git log -1 --format=%H`. Require all to agree and order the last one before the first selected successful step, allowing ties at one-second resolution. Confirm the tested commit, tree and parents in Git independently. `cpu.tsv` maps all build rows back to the checked-out names in slot order. Use the reported table totals because the individual rows are rounded separately.

[run.c](scripts/run.c) checks the selected evidence in a successful single-attempt export. It takes the tested commit as an argument and, for the PR, its branch head as a separate argument. It requires two distinct host jobs for the code PR or five for the full candidate, one successful step set per Wavefront item, their matching checkouts, successful required contexts and the Wavefront verdict. The real draw and coverage readers remain necessary. This extract cannot prove that the correct holder was assigned or that all other jobs, artifacts and checks were authentic. Mutate v3-2, a selected checkout, the page total or an individual step under a successful job, as in `job-faults.tsv`. Require refusal.

For the production-reader comparison, compile `qualification.c` and `nightly.c` with the CI flags. Run their self-tests. Hold all other inputs successful or correctly skipped on seeded code PR and candidate fixtures while varying `HOSTS_RESULT`. Feed `nightly coverage --run RUN --auxiliary SELECTION` the job facts produced by projecting fields 2, 5, 6 and 10 of `jobs.tsv` after a leading `job` field, tab-separated. In the captured cases `SELECTION` is `,` before the move and `,build,` after it. Compare the unmodified facts and those obtained after changing only field 3, the attempt. They are identical. This isolates an evidence limitation. It does not show that GitHub actually carried a stale job in the observed candidate.

### Repeat the job-level refusals

Run from the record root with `out` set by the first check. This replays all 188 mutations from the four candidate and two PR exports. Each test starts from the original files. The parent stays green and the two required checks remain successful. For skipped steps with multiple matches, change only the first success in the export, except that the AVX2 gates must be changed on v3-2 itself. Check both exit status and reason. A wrong attempt must fail even when the run and SHA still match.

```sh
set -eu
mkdir "$out/refusals"
for p in pre post after changed pr pr/receipt; do
    (
        here=$PWD/$p
        cd "$out/refusals"
        cp "$here"/run.tsv "$here"/jobs.tsv "$here"/checkout.tsv "$here"/steps.tsv .
        set -- "$(awk '$1=="commit" {print $2}' "$here/base.txt")"
        case "$p" in pr|pr/receipt) set -- "$@" "$(awk '$1=="parents" {print $3}' "$here/base.txt")" ;; esac
        "$out/run" "$@" > good
        cmp good "$here/demand.txt"
        head_sha=$(cut -f4 run.tsv)
        while IFS="$(printf '\t')" read -r fault code expected; do
            awk -F '\t' -v f="$fault" -v head="$head_sha" '
                BEGIN {
                    OFS="\t"
                    old="2025-01-01T00:00:00Z"
                    wrong="0000000000000000000000000000000000000000"
                    gate="Run the AVX2 wavefront gates"
                    if (index(f,"skipped in successful job: ")==1) {
                        step=f
                        sub(/^skipped in successful job: /,"",step)
                    }
                }
                FILENAME==ARGV[1] {
                    if (f=="lost-unallocated" && $6=="skipped" && !lost++) next
                    if ($10=="Other hosts / Linux x86-64 AVX2 (v3-2)") {
                        owner=$1
                        last=$9
                        if (f=="missing") next
                        if (f=="duplicate") print > "jobs.tsv"
                        if (f=="wrong-attempt") $3+=1
                        if (f=="omitted-attempt") $3=""
                        if (f=="sha") $4=wrong
                        if (f=="run") $2="9"
                        if (f=="failure" || f=="skipped" || f=="cancelled") $6=f
                        if (f=="malformed-time") $8="2026-02-31T11:57:46Z"
                    }
                    print > "jobs.tsv"
                }
                FILENAME==ARGV[2] {
                    if ($1==owner && $7==gate && $4=="success") {
                        if (f=="missing-step") next
                        if (f=="duplicate-step") print > "steps.tsv"
                        if (f=="wrong-job") $1="123"
                        if (f=="outside-time") $5=old
                        if (f=="failed-step") $4="failure"
                    }
                    if ($4=="success" && $7==step && (step!=gate || $1==owner) && !hit++) $4="skipped"
                    print > "steps.tsv"
                }
                FILENAME==ARGV[3] {
                    if ($2=="v3-2") {
                        if (f=="missing-checkout") next
                        if (f=="repeated-checkout") print > "checkout.tsv"
                        if (f=="wrong-checkout") $4=wrong
                        if (f=="wrong-role") $2="v3-1"
                        if (f=="late-checkout") $3=last
                        if (f=="outside-checkout") $3=old
                    }
                    if (f=="all-on-PR-head") $4=head
                    print > "checkout.tsv"
                }
            ' "$here/jobs.tsv" "$here/steps.tsv" "$here/checkout.tsv"
            status=0
            "$out/run" "$@" > bad 2> reason || status=$?
            test "$status" = 1 && test "$code" = 1 || { echo "unexpected status on $p $fault" >&2; exit 1; }
            printf '%s\n' "$expected" | cmp - reason
        done < "$here/job-faults.tsv"
        printf '%s: %s controls passed\n' "$p" "$(wc -l < "$here/job-faults.tsv")"
    )
done
```

### Exercise the actual page and step readers offline

Use the pin's `nightly-fixtures.c` for the repository's fake GitHub CLI. From the exported root set `fixture` to the path of that file, `out` to a fresh absolute temporary directory and `ci` to the CI tools directory. Work in a network-isolated environment without tokens. Build with the workflow flags.

```sh
printf '%s\n' '#define main unused_fixture_main' "#include \"$fixture\"" '#undef main' \
    'int main(void) { return fputs(fake_gh, stdout) < 0; }' > "$out/emit.c"
clang -std=c17 -O2 -Wall -Wextra -Werror -I. "$out/emit.c" -o "$out/emit"
"$out/emit" > "$out/fake-gh"
chmod 700 "$out/fake-gh"
clang -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing "$ci/nightly-worker.c" -o "$out/worker"
cc -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing "$ci/nightly.c" -o "$out/nightly"
cc -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing "$ci/qualification.c" -o "$out/qualification"
clang -std=c17 -O2 -Wall -Wextra -Werror "$ci/receipt.c" -o "$out/receipt"
export FIXTURES="$out" NIGHTLY_GH="$out/fake-gh" NIGHTLY_TEST_TOOL="$out/nightly"
export NIGHTLY_COVERAGE_TRIES=1 GITHUB_REPOSITORY=buster14a/buster
case "$phase" in
    pre) export AUXILIARY=, ;;
    post) export AUXILIARY=,build, ;;
    *) exit 1 ;;
esac
export GITHUB_RUN_ID="$(cut -f1 "$study/$phase/run.tsv")"
export GITHUB_SHA="$(cut -f4 "$study/$phase/run.tsv")" GITHUB_RUN_ATTEMPT=1
```

For `worker.tsv` make the baseline page below from `jobs.tsv`. Use the actual auxiliary selection. For the code candidate fixture set `HOSTS_RESULT=success` to isolate the coverage outcome. For each variant use a fresh output directory and set `COVERAGE_RESULT` from the worker's exit status. Keep the remaining inputs as in the passing control.

```sh
page="$out/jobs-$GITHUB_RUN_ID.json"
jq -Rn '[inputs | split("\t") | {id: (.[0]|tonumber), run_id: (.[1]|tonumber),
    run_attempt: (.[2]|tonumber), head_sha: .[3], status: .[4], conclusion: .[5], name: .[9]}]
    | {total_count:length, jobs:.}' < "$study/$phase/jobs.tsv" > "$page"
export EVENT_NAME=merge_group CODE_CHANGED=true PR_DRAFT=false HARDWARE=skip
export CHANGES_RESULT=success SIZE_RESULT=success DCO_RESULT=success EVIDENCE_RESULT=success
export GLUE_RESULT=success GLUE_SELECTED=true ANALYZER_RESULT=success
export PERFORMANCE_RESULT=success PERFORMANCE_SELECTED=true TEST_RESULT=success
export WAVEFRONT_RESULT=success BENCHMARK_RESULT=skipped HOSTS_RESULT=success FUZZ_RESULT=success
export COVERAGE_RESULT=success
"$out/worker" coverage "$out/baseline" || export COVERAGE_RESULT=failure
sha256sum "$out/baseline/coverage-facts.tsv"
"$out/qualification"
```

Change only the v3-2 job. Remove it and adjust the total, set its conclusion, increment its run ID, repeat another job's ID, remove it without adjusting the total, change the attempt to 2 or delete that field. For the carried-owner control request attempt 2 and give every job except v3-2 attempt 2. Verify each `calls.log` entry requests `api --paginate repos/buster14a/buster/actions/runs/RUN/jobs?per_page=100&filter=latest`. The original fixture included step names and conclusions. The worker does not use them. Compare the SHA-256 of `coverage-facts.tsv` for each case.

For `receipt.tsv` start with the full saved job pages including steps. Use the `9700x.yml` step projection on all jobs, including the blank step for a job with no steps. Run `receipt queue STEPS --files FILES` on each variant. Supply the actual `git diff --no-renames --name-only COMMIT^1 COMMIT`, then a list containing only `docs/ci.md`, then one containing a `restructure.map` path. For each mutation start from a fresh copy. Empty the list of steps, remove the successful comparison step, skip v3-2's gate, skip all four successful AVX2 gate steps, fail only v3-2's gate, or skip one or both vector-layer checks. Leave job conclusions intact. The saved hash covers the step TSV and the counts are queue entries shown by steps divided by **all** inventory entries. The baseline also has three entries for the job asking and 34 that do not belong to the queue.
