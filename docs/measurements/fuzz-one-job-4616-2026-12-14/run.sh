#!/usr/bin/env bash
# Runs the extracted fuzz steps in order from the repository root, as a runner would on the happy path: each step's
# env, then GITHUB_ENV's lines; stops at the first failing step that isn't continue-on-error (only the host report).
set -uo pipefail
steps=$1 root=$2 temp=$3
mkdir -p "$temp/runner"
export RUNNER_TEMP="$temp/runner" GITHUB_ENV="$temp/github-env" GITHUB_OUTPUT="$temp/github-output" GITHUB_STEP_SUMMARY="$temp/summary" GITHUB_EVENT_NAME=merge_group
: > "$GITHUB_ENV"; : > "$GITHUB_OUTPUT"; : > "$GITHUB_STEP_SUMMARY"
printf '%s\n' BUSTER_HOST_ARCH=vector BUSTER_SANITIZER=address BUSTER_FUZZ_AVAILABLE=1 BUSTER_LINKER=lld BUSTER_TOOLCHAIN=path >> "$GITHUB_ENV"
cd "$root"
for file in $(jq -r '.[] | select(.uses == "") | .file' "$steps/index.json"); do
    name=$(jq -r ".[] | select(.file == \"$file\") | .name" "$steps/index.json")
    mapfile -t step_env < <(jq -r ".[] | select(.file == \"$file\") | .env | to_entries[] | \"\(.key)=\(.value)\"" "$steps/index.json")
    mapfile -t job_env < "$GITHUB_ENV"
    start=$SECONDS
    env "${job_env[@]}" "${step_env[@]}" bash --noprofile --norc -eo pipefail "$steps/$file.sh" > "$temp/step-$file.log" 2>&1
    status=$?
    printf '%s\t%s\t%ss\t%s\n' "$file" "$status" "$((SECONDS - start))" "$name"
    if [ "$status" -ne 0 ] && [ "$file" != 14 ]; then
        tail -20 "$temp/step-$file.log"
        exit "$status"
    fi
done
