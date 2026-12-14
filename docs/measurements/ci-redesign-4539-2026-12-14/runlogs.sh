#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#
# Read the log archive (actions/runs/RUN/logs) of a cohort's latest LIMIT
# passing first-attempt merge-queue runs and keep only these fields, appended
# to OUTPUT's tables; the archives themselves are dropped:
#
#   runlogs.sh RAW COHORT LIMIT OUTPUT
#
# uploads.tsv   cohort run job artifact bytes
#               every "Artifact NAME has been successfully uploaded! Final
#               size is N bytes" line: the run's whole artifact volume,
#               including artifacts whose retention has since expired
# warnings.tsv  cohort run job kind text
#               download-retry: download-artifact-retry's "Artifact download
#               attempt N/3 failed"; parent-retry: parent-objects.sh's
#               "Parent object archive ... download attempt N/M ..."
# builders.tsv  cohort run job row item ancestor_distance ancestor_run
#               cacheable hits remote_hits build_s
#               the jobs that built a compiler (their "Build the external
#               Clang pragma oracle, the clang server and the compiler" step
#               succeeded); ancestor "none" after "No verified first-parent
#               objects", "-" where the row reads no objects; build_s sums the
#               job's successful "Build ..." steps
# headings.tsv  cohort run job row item status title
#               every inventory heading the parallel runner reported
#               ("##[group]TITLE [N CPUs]: passed in ...")
# fuzz.tsv      cohort run job item runs seed elf_entry
#               each libFuzzer "Done N runs" line, the seed libFuzzer
#               reported before it, and whether the ELF import's entry was
#               the one that ran
#
# row is the job's workflow row: vector, native, fuzz, regressions, bootstrap
# or other, from the job's name.
set -euo pipefail
raw=${1:?RAW} cohort=${2:?COHORT} limit=${3:?LIMIT} output=${4:?OUTPUT}
repository=buster14a/buster
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
list="$raw/$cohort/runs-9700x.yml-merge_group.json"
jq -r '[.[] | select(.status == "completed" and .conclusion == "success" and .run_attempt == 1)] | sort_by(.created_at) | .[-'"$limit"':][] | .id' "$list" > "$work/runs"
while IFS= read -r run; do
    jobs="$raw/$cohort/jobs/$run.json"
    [[ -s "$jobs" ]] || continue
    if grep -q "^$cohort	$run	" "$output/uploads.tsv" 2> /dev/null; then continue; fi
    rm -rf "$work/logs" "$work/logs.zip"
    for attempt in 1 2 3; do
        if timeout 300 gh api "repos/$repository/actions/runs/$run/logs" > "$work/logs.zip" 2> /dev/null && unzip -q -o "$work/logs.zip" -d "$work/logs" 2> /dev/null; then break; fi
        rm -rf "$work/logs" "$work/logs.zip"
        sleep $((attempt * 5))
    done
    if [[ ! -d "$work/logs" ]]; then
        printf 'runlogs: %s %s: log archive unavailable\n' "$cohort" "$run" >&2
        continue
    fi
    # The archive names each job's log "N_NAME.txt", NAME being the job's name with " / " as " _ ".
    jq -r '.jobs[] | select(.run_attempt == 1) | [(.name | gsub(" / "; " _ ")), .id,
        (if (.name | test("\\(native")) then "native" elif (.name | test("^libFuzzer")) then "fuzz"
         elif (.name | test("regressions|build-regression|Build regressions")) then "regressions"
         elif (.name | test("bootstrap|Self-host")) then "bootstrap"
         elif (.name | test("\\(vector")) then "vector" else "other" end),
        (if any(.steps[]?; .name == "Build the external Clang pragma oracle, the clang server and the compiler" and .conclusion == "success")
         then ([.steps[]? | select((.name | test("^Build ")) and .conclusion == "success") | (.completed_at | fromdate) - (.started_at | fromdate)] | add // 0 | tostring)
         else "-" end)] | @tsv' "$jobs" > "$work/names.tsv"
    for file in "$work/logs"/*.txt; do
        base=$(basename "$file" .txt)
        name=${base#*_}
        meta=$(awk -F'\t' -v name="$name" '$1 == name { print $2 "\t" $3 "\t" $4; exit }' "$work/names.tsv")
        [[ -n "$meta" ]] || meta=$(printf -- '-\tother\t-')
        IFS=$'\t' read -r job row build <<< "$meta"
        awk -v cohort="$cohort" -v run="$run" -v job="$job" -v row="$row" -v build="$build" -v out="$output" '
            { line = $0; sub(/^[0-9T:.Z-]+ /, "", line) }
            item == "" && line ~ /^(Vector item|Item) [a-z][0-9]+:/ { item = line; sub(/^(Vector item|Item) /, "", item); sub(/:.*/, "", item) }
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
    printf 'runlogs: %s %s: %s job logs\n' "$cohort" "$run" "$(ls "$work/logs"/*.txt | wc -l)" >&2
done < "$work/runs"
