# Checking the evidence

Start with [the result](README.md) and [the historical timing calculation](timing.md). The commands here run from this directory. The programs are small single-purpose checks on these pinned snapshots. They neither read live CI state nor grant permission to skip jobs.

## Check the tables without a compiler checkout

Use a C17 compiler and OpenSSL's development package. Review the sources, change `phase` if checking another snapshot and use an empty private output directory. This check parses data only. It never executes a command from a table.

```sh
set -eu
out=$(mktemp -d)
phase=pre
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
cd ../pr
"$out/run" "$(awk '$1 == "commit" {print $2}' base.txt)" "$(awk '$1 == "parents" {print $3}' base.txt)" > "$out/pr.txt"
cmp "$out/pr.txt" demand.txt
```

`targets.tsv` is the selector's prediction, with all its build users. `baseline.tsv` comes from observed compiler outputs, with the three separate static links at the end. `ownership.tsv` adds the rehearsal and the designated owner of each secondary output. The assertable sets in [inventory.c](scripts/inventory.c) are independent of the runner. They reject changed membership or unequal overlapping manifests within a host tier. The vector and v3 sets are intentionally separate. [verify.c](scripts/verify.c) reconstructs the hashes from the captured arguments and file dictionary. This checks internal consistency. A new compile is needed to reproduce the reported contents. None of these tools authenticates the data source.

### Gates and inventory

In the pinned `inventory.txt` take every ID with a `today` entry for `wf_gates` or `hosts.yml` and those with a `drawn.yml` entry under `compiler/`, `hosts/`, `ci/sanitizer` or `ci/vector`. In source order, list **every** `today` entry for the selected IDs, including the other ways of showing the same ID. Preserve the owner, text and line number. Group `wf_gates --fixture` under `self`, which invokes those suites. The existing inventory check also verifies both directions between the source and its tests.

For `gates.tsv` read completed `==> GATE [name]: PASS` lines in the local gate receipts and require final success. The table shows which gate each job completed. It does not imply, for example, that every `build` does every glibc or startup check. The checks apply to its particular outputs. Use the slot and side-check evidence as well. For `related.tsv` join each workflow entry in `tests.tsv` to steps with exactly its name on completed, allocated successful jobs. Use the parent job to distinguish the test row (`hosted-correctness.yml`), Wavefront and fuzz rows (`drawn.yml`), AVX2 jobs (`hosts.yml`) and analyzer (`9700x.yml`). Count success and skip separately. The table includes unassigned draw candidates. Its conditional skips do not authorize a selected holder to skip any required step.

### Input formats

* Each line in `ITEM.argv.tsv` has working directory, `BUSTER_HOST_ARCH`, `BUSTER_SANITIZER`, `BUSTER_WF_HOST_TIER` and then one column per actual Clang argument starting at `argv[0]`. `(unset)` means absent. Order within a command matters. Independent children can start in any order. The v3-5 line comes from its own shell command, outside the gate trace.
* `ITEM.inputs.tsv` has output basename, command SHA-256, dependency count, dependency SHA-256, preprocessed SHA-256 and complete output SHA-256. A link has `link 0 - -` between the name and final hash. Its object, ordered link arguments, final executable and post-link checks are accounted for separately.
* For the command hash feed working directory, effective tier and every argument in order, terminating **each** field with one NUL. Only the single path after `-o` becomes its basename. The two parent settings stay visible and are checked by role. These exports test the effects of those specific differences. No environment difference is generally safe to ignore.
* `files.tsv` lists content SHA-256 and absolute path. `by-target.tsv` gives row, basename and **one-based** indices into that dictionary in the order Clang emitted dependencies. For the dependency hash feed path, NUL, lowercase hexadecimal file hash, NUL, for each index. This is a dependency closure. The expanded bytes check include effects and macro choices separately.
* `effective.txt` records Clang's `-###` rendering for the 12 pairs. Both renderings matched after normalizing the six random hexadecimal digits in the temporary object name and the secondary output directory in `-dumpdir` and the linker's `-o`. Each temporary was the same object at compiler output and linker input. `effective.tsv` hashes each rendering including final newlines and excluding the `===` marker. `environment.txt` and `additional.txt` record resolved tools, startup files, libraries, sanitizer runtimes and ignorelists. These are local files. The hosted runner image version alone cannot establish their contents.
* `cases.tsv` records the case, exit status, then lengths and SHA-256 values of source, stdout, stderr and optional object. A dash means not applicable. A zero and the empty digest represent a real empty stream. The hashes in `cases.txt` cover the rows without the header, independently for the complete and rehearsed AVX2 sides.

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

[trace.c](scripts/trace.c) observes `execvp` in the build phase and excludes fixture subprocesses. It still executes every command. Check exit status, the final build table and the whole run before accepting the trace. Earlier captures of the secondary and v3-2 jobs used the same recorder before the fixture filter was added. Neither ran fixture children in its build trace. The failed initial setup with missing X11 linker names supplied no accepted gate results. After provisioning those libraries the clean w1 build passed. A standalone invocation of the layer test in the corrected environment supplied w1's layer evidence.

**Only feed [inputs.c](scripts/inputs.c) a trusted trace just made locally.** It runs the compiler. For each compile it restores the three recorded settings, redirects the output to a temporary file and appends `-E -Qunused-arguments -MD -MF /tmp/local-6507.d -MT deps`. It hashes the dependency files, expanded output and original build output. Use isolated temporary directories and unmodified inputs. The simple dependency parser assumes the absolute unescaped paths of these snapshots. Form the file dictionary by sorting unique hash and path pairs by path in the C locale. Reject any path with multiple hashes. Replace each target's sequence of pairs with the corresponding indices. Expand it back and compare the result with each original `deps.tsv`.

For the 12 pairs also run their original arguments with `-###` in the same environment. Compare raw outputs with `cmp`. Compare the host probes and B2 dependency files in `ITEM.side.txt`, and both sets of QEMU checks, including explicit tier requests, against `startup.txt`. Compile and run the reference, emulation and main objects in the vector-layer steps in both workflows. Only w1 requires AVX-512 explicitly. For v3-5 the local replay built the distinct fuzzer, checked `-help=1` and the detector policy. For its seed digest, from the workflow's fixture root, use `find . -type f \( -name '*.c' -o -name '*.h' \) -print0 | LC_ALL=C sort -z | xargs -0 sha256sum | sha256sum`. The actual campaign, crash proof, replay and retention results are from the pinned candidate.

## Rehearsal and planted failures

Run `inventory PHASE pair` against the fresh manifests, check the probe hashes and complete the full comparison **first**. Use only a disposable copy of the gates. Insert `#include "shadow.h"` after the loop filling `want`, before the build log array. In the guard before `wf_b2_checker_alone` replace `want[13]` with `(want[13] || rehearsal)`. Add the source directory and `scripts` to `-iquote`, and compile as for `trace`. Only in that process set `BUSTER_6507_REHEARSAL=offline`. [shadow.h](scripts/shadow.h) checks the selected sets before subtracting v3-2 and leaves the runner's waits and checks in place. It has no hosted evidence reader. Confirm the marker and all 12 results. Compare every retained binary and static link, and confirm the disjoint union of both sets against `second.inputs.tsv`.

Run the original `wf_host_diff --zen5-dir VECTOR --v3-dir SECOND --inputs "$RUNNER_TEMP/wavefront-inputs" --repo .` twice, substituting the rehearsal directory on the second pass. For the per-case check also build a disposable observer linked with `-lcrypto`. Include [cases.h](scripts/cases.h) immediately before `wf_hd_compare_pair`. At the end of that function, only for `ok && !check_quiet`, call `record_case(label, argv_b, cwd, rc_b, out_b, err_b, rc_b == 0 ? obj_b : NULL)`. After the increment of `cfg->tier_checks` call `record_case(names[i], av, cfg->tmp_dir, rc, out_path, err_path, NULL)`. Start each run with an empty `/results/cases.tsv`. Require the original successful verdict, all groups and distinct labels, and identical rows.

* Use an empty input directory for v3-2. Require five missing-input errors and no gate start. The standalone build itself does not consume those corpora.
* Overlay the equivalence source with `#error BUSTER_6507_UNIQUE_EQUIV`. Require its compile and build to fail in both the full and reduced secondary sets. Separately, only at include level zero, append a direct include of an empty `/results/buster6507.h` to the B2 verifier. Require the forbidden-include diagnostic in the reduced build.
* Put [fault.c](scripts/fault.c) compiled under the C driver's basename in a temporary AVX2 directory. Link the optimizer and C++ names there to the real drivers. Set `BUSTER_V3_CC` to the real C driver and `BUSTER_FAULT` to `object` or `message`. Require a byte-zero mismatch of the appropriate kind in both comparisons. The wrapper preserves the exit status.
* In separate scratch directories omit the C, optimizer and C++ driver in turn from each tier. Point to the original files for the other five. Check for the missing-driver error in all six runs, then also check an empty `opt_exec` fixture directory. For the C++ test use the per-case observer on a disposable fixture tree pointing to all the original inputs except `text-long.cpp`. Omit it, then expose its same contents as `text-6507.cpp`. Compare the sorted case names in each run, including multiplicity, with the original 131. The last three hashes in `driver-controls.txt` cover these lists with LF terminators in the C locale.
* Mutate copies of the input tables, command files and jobs. [attempt.c](scripts/attempt.c) also exercises synthetic exact-identity records for PRs and candidates, including a complete but stale set. Its integers stand for exact identities supplied by a trusted enumerator. Real production evidence would have to establish all of them and their authenticity independently.

## Hosted evidence and result readers

`required.tsv` is a read of `rules/branches/main` when the pin was current, restricted to rule ID, source, app and required context. For each observed PR or candidate fetch `actions/runs/RUN` and all `actions/runs/RUN/jobs?filter=all` pages. Check the repository, workflow, event, SHA, total counts, unique job IDs and attempts. `run.tsv` lists run ID, workflow, event, API head SHA, attempt, creation, status, conclusion, repository ID and API total job count. `jobs.tsv` lists job ID, run, attempt, SHA, status, conclusion, whether a runner was allocated, start, end and name. `steps.tsv` retains relevant steps from allocated Wavefront candidates and AVX2 jobs with job ID, number, status, conclusion, start, end and name. `hosted.txt` extracts the platform, gate, detector, comparison and CPU lines from matching job logs. `checkout.tsv` records job ID, role, last checkout timestamp to whole seconds and tested SHA. In each relevant job log find the result of every checkout’s `git log -1 --format=%H`. Require all to agree and order the last one before the first selected successful step, allowing ties at one-second resolution. Confirm the tested commit, tree and parents in Git independently. `cpu.tsv` maps all build rows back to the checked-out names in slot order. Use the reported table totals because the individual rows are rounded separately.

[run.c](scripts/run.c) checks the selected evidence in a successful single-attempt export. It takes the tested commit as an argument and, for the PR, its branch head as a separate argument. It requires two distinct host jobs for the code PR or five for the full candidate, one successful step set per Wavefront item, their matching checkouts, successful required contexts and the Wavefront verdict. The real draw and coverage readers remain necessary. This extract cannot prove that the correct holder was assigned or that all other jobs, artifacts and checks were authentic. Mutate v3-2, a selected checkout, the page total or an individual step under a successful job, as in `job-faults.tsv`. Require refusal.

For the production-reader comparison, compile `qualification.c` and `nightly.c` with the CI flags. Run their self-tests. Hold all other inputs successful or correctly skipped on seeded code PR and candidate fixtures while varying `HOSTS_RESULT`. Feed `nightly coverage --run RUN --auxiliary SELECTION` the job facts produced by projecting fields 2, 5, 6 and 10 of `jobs.tsv` after a leading `job` field, tab-separated. Use the auxiliary selection for the matching candidate. Compare the unmodified facts and those obtained after changing only field 3, the attempt. They are identical. This isolates an evidence limitation. It does not show that GitHub actually carried a stale job in the observed candidate.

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
