#!/usr/bin/env bash
# Read the log archive (actions/runs/RUN/logs) of selected runs and keep
# uploads, warnings, builders, headings and fuzz campaigns; archives dropped.
#   runlogs.sh LIST OUTPUT
set -euo pipefail
list=${1:?LIST} output=${2:?OUTPUT}
repository=buster14a/buster
mkdir -p "$output"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
# headerless tables appended; remove previous run's derived tables for idempotence
for f in uploads warnings builders headings fuzz; do : > "$output/$f.tsv"; done
while IFS=$'\t' read -r cohort run; do
    [[ -n "$run" ]] || continue
    rm -rf "$work/logs" "$work/logs.zip"
    ok=0
    for attempt in 1 2 3; do
        if timeout 300 gh api "repos/$repository/actions/runs/$run/logs" > "$work/logs.zip" 2> /dev/null && unzip -q -o "$work/logs.zip" -d "$work/logs" 2> /dev/null; then ok=1; break; fi
        rm -rf "$work/logs" "$work/logs.zip"
        sleep $((attempt * 3))
    done
    if [[ "$ok" != 1 || ! -d "$work/logs" ]]; then
        printf 'runlogs: %s %s: unavailable\n' "$cohort" "$run" >&2
        continue
    fi
    # Top-level files are the per-job logs; nested directories repeat step logs.
    # job meta from the run's jobs API (local raw cache), or live if absent
    jobs="/tmp/opencode/ci-data/raw/all/jobs/$run.json"
    if [[ ! -s "$jobs" ]]; then jobs="$work/jobs.json"; gh api "repos/$repository/actions/runs/$run/jobs?filter=all&per_page=100" > "$jobs"; fi
    jq -r '.jobs[] | select(.run_attempt == 1) | [(.name | gsub(" / "; " _ ")), .id,
        (if (.name | startswith("Wavefront gates")) then "wavefront"
         elif (.name | startswith("libFuzzer")) then "fuzz"
         elif (.name | test("\\(vector")) then "vector"
         elif (.name | test("Auxiliary \\(build.yml\\)")) then "build"
         elif (.name | test("^Clang Static Analyzer")) then "analyzer" else "other" end),
        (if any(.steps[]?; .name == "Build the compiler" and .conclusion == "success")
         then ([.steps[]? | select((.name | test("^Build ")) and .conclusion == "success") | (.completed_at | fromdate) - (.started_at | fromdate)] | add // 0 | tostring)
         else "-" end)] | @tsv' "$jobs" > "$work/names.tsv"
    for file in "$work/logs"/*.txt; do
        [[ -e "$file" ]] || continue
        base=$(basename "$file" .txt)
        name=${base#*_}
        meta=$(awk -F'\t' -v name="$name" '$1 == name { print $2 "\t" $3 "\t" $4; exit }' "$work/names.tsv")
        [[ -n "$meta" ]] || meta=$(printf -- '-\tother\t-')
        IFS=$'\t' read -r job row build <<< "$meta"
        awk -v cohort="$cohort" -v run="$run" -v job="$job" -v row="$row" -v build="$build" -v out="$output" '
            { line = $0; sub(/^[0-9T:.Z-]+ /, "", line) }
            item == "" && line ~ /^(Vector item|Item) [a-z]+[0-9]+:/ { item = line; sub(/^(Vector item|Item) /, "", item); sub(/:.*/, "", item) }
            line ~ /^Artifact .* has been successfully uploaded! Final size is [0-9]+ bytes/ {
                name = line; sub(/^Artifact /, "", name); sub(/ has been successfully uploaded!.*/, "", name)
                size = line; sub(/.*Final size is /, "", size); sub(/ bytes.*/, "", size)
                printf "%s\t%s\t%s\t%s\t%s\n", cohort, run, job, name, size >> (out "/uploads.tsv")
            }
            line ~ /Artifact download attempt [0-9]\/3 failed/ && line !~ /printf/ {
                text = line; sub(/^.*::warning::/, "", text); gsub(/\t/, " ", text)
                printf "%s\t%s\t%s\tdownload-retry\t%s\n", cohort, run, job, text >> (out "/warnings.tsv")
            }
            line ~ /^Parent object archive .* download attempt [0-9]+\/[0-9]+ (timed out|failed)/ {
                text = line; gsub(/\t/, " ", text)
                printf "%s\t%s\t%s\tparent-retry\t%s\n", cohort, run, job, text >> (out "/warnings.tsv")
            }
            line ~ /^Using compiler objects from first-parent ancestor / {
                n = split(line, word, " ")
                for (i = 1; i <= n; i++) { if (word[i] == "distance") distance = word[i + 1]; if (word[i] == "run") ancestor = word[i + 1] }
                sub(/,$/, "", distance); sub(/,$/, "", ancestor)
            }
            line ~ /^No verified first-parent objects for / { distance = "none"; ancestor = "none" }
            line ~ /^Cacheable calls:/ { split(line, a, /[ \/]+/); cacheable = a[3]; section = "overall" }
            line ~ /^Local storage:/ { section = "local" }
            line ~ /^Remote storage:/ { section = "remote" }
            line ~ /^ +Hits:/ { split(line, a, /[ \/]+/); if (section == "overall" && hits == "") hits = a[3]; if (section == "remote" && remote == "") remote = a[3] }
            line ~ /^##\[group\].*: (passed|failed|skipped) in [0-9.]+ s/ {
                title = line; sub(/^##\[group\]/, "", title)
                status = title; sub(/ in [0-9.]+ s.*/, "", status); sub(/.*: /, "", status)
                sub(/: (passed|failed|skipped) in [0-9.]+ s.*/, "", title); sub(/ \[[0-9]+ CPUs?\]$/, "", title); gsub(/\t/, " ", title)
                heading[++headings] = status "\t" title
            }
            line ~ /^INFO: Seed: / { seed = line; sub(/^INFO: Seed: /, "", seed) }
            line ~ /^Buster fuzz entry: ELF import/ { elf = 1 }
            line ~ /^Done [0-9]+ runs in / {
                runs = line; sub(/^Done /, "", runs); sub(/ runs.*/, "", runs)
                done_runs[++dones] = runs "\t" (seed == "" ? "-" : seed) "\t" (elf ? 1 : 0)
                seed = ""; elf = 0
            }
            END {
                for (i = 1; i <= headings; i++) printf "%s\t%s\t%s\t%s\t%s\t%s\n", cohort, run, job, row, item == "" ? "-" : item, heading[i] >> (out "/headings.tsv")
                for (i = 1; i <= dones; i++) printf "%s\t%s\t%s\t%s\t%s\n", cohort, run, job, item == "" ? "-" : item, done_runs[i] >> (out "/fuzz.tsv")
                if (build != "-")
                    printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", cohort, run, job, row, item == "" ? "-" : item,
                        distance == "" ? "-" : distance, ancestor == "" ? "-" : ancestor,
                        cacheable == "" ? "-" : cacheable, hits == "" ? "-" : hits, remote == "" ? "-" : remote, build >> (out "/builders.tsv")
            }' "$file"
    done
    printf 'runlogs: %s %s ok\n' "$cohort" "$run"
done < "$list"
for f in uploads warnings builders headings fuzz; do printf '%s: %s lines\n' "$f" "$(wc -l < "$output/$f.tsv")"; done
