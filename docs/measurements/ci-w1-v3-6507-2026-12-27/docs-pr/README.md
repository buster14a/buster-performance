# A green documentation PR cannot fill a trial slot

[PR #6562](https://github.com/buster14a/buster/pull/6562) provides a real out-of-scope control for [#6507](https://github.com/buster14a/buster/issues/6507). [Only two Markdown files changed](diff.tsv). Both required checks passed. Wavefront and Other hosts were skipped, so there is no w1 or v3-2 run to compare. Count this as **zero trial observations**.

## Hosted check

[Run 52154732078, attempt 1](https://github.com/buster14a/buster/actions/runs/52154732078/attempts/1) lists branch head `255cf442d26a6e058b22c39f7bc3ce439d1a125f`. The [tested commit](base.txt) was `cd6a45b5fa740b3aa252772eabd7f2a6e9c3667d`. Its first parent was `5160460ab17416493582f3a9b00ae73c2e239dc5` and the second was the head. I fetched `refs/pull/6562/merge`, checked both parents and reproduced its tree with `git merge-tree --write-tree`. A Git diff from [the #6552 code replay](../changed/README.md) to that tested commit, excluding `docs`, was empty.

The [latest standalone checkout SHA printed in each allocated job](checkout.tsv) agrees with the tested commit. The columns give job ID, UTC log timestamp and SHA. I checked every such SHA in each job, including the two required jobs. Both [contexts](checks.tsv) matched [the main rule](required.tsv) on the branch head and GitHub Actions app 15368. In `checks.tsv` the fields are app, name, head, status, conclusion, UTC completion time and URL.

| From [the run](run.tsv) and [job page](jobs.tsv) | Observed |
| --- | ---: |
| [Measurement storage policy](https://github.com/buster14a/buster/actions/runs/52154732078/job/161273659487) from creation | 34 s |
| [Integration qualification](https://github.com/buster14a/buster/actions/runs/52154732078/job/161274158619) from creation | 90 s |
| Allocated / skipped | 6 / 19 |
| Allocated runner seconds / minutes | 153 / 2.55 |

The total includes the [coverage record](https://github.com/buster14a/buster/actions/runs/52154732078/job/161274230054) after qualification. Exclude skipped rows before subtracting timestamps. Some of those unallocated rows have an API completion timestamp one second earlier than their start timestamp. None contributes negative cost.

When asked to verify this as a **code** PR, [the offline reader](../scripts/run.c) [refused it](ineligible.txt) at the check for both contexts **and the Wavefront verdict**, before reading any steps. This is the intended distinction between a correctly qualified documentation change and trial evidence. It does not imply a failed PR. The two check latencies are outside the [historical study](../timing.md).

## Local vector control

I also used an archive of the exact PR test merge to run the unmodified w2 command locally. This is independent of the hosted documentation checks above. The gate runner and input fetcher matched the binaries from the #6552 export byte for byte. All repository and corpus hashes in [its pin](../changed/base.txt) verified. I used the same [isolated environment](../reproduce.md#reproduce-the-build-evidence), a fresh tmpfs at `/dev/shm`, CPUs 0,1,3,4, the original timeout and the [workflow's build and execution arguments](https://github.com/buster14a/buster/blob/cd6a45b5fa740b3aa252772eabd7f2a6e9c3667d/.github/workflows/drawn.yml#L456-L486). This run had no command recorder or `--keep-tmp`.

```sh
export BUSTER_HOST_ARCH=vector
unset BUSTER_SANITIZER
clang -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing src/buster/tools/ci/fetch-pinned.c -o "$RUNNER_TEMP/fetch-pinned"
"$RUNNER_TEMP/fetch-pinned" wavefront "$RUNNER_TEMP/wavefront-inputs"
test "$(realpath /usr/lib/clang/23/include)" = "$(realpath "$BUSTER_CLANG_RESOURCE_DIR/include")"
clang -std=c17 -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o "$RUNNER_TEMP/wf_gates"
"$RUNNER_TEMP/wf_gates" --only build,opt,san --arch vector --inputs "$RUNNER_TEMP/wavefront-inputs" \
    --clang "$(command -v clang)" --tmp /dev/shm/wf_gates --require-qemu
```

The [local w2 log](w2.txt) shows a full pass. The three gates took 4.68, 129.18 and 262.02 seconds respectively. The runner reported 395.95 seconds in total and 312.33 compile CPU seconds across 12 compiles. This result is for the newer test tree. It does not change the [six local timeouts at Mod 2](../post/README.md#timeouts-in-the-vector-control). Keep w2 in both arms. These local times contribute neither hosted cost nor trial savings.

## Check the exclusion

From this directory use the [same run and job formats](../reproduce.md#hosted-evidence-and-result-readers) as for code PRs. The input to `jobs.tsv` was the complete attempt-specific API response from `actions/runs/52154732078/attempts/1/jobs`. With an AWK that provides `mktime`, the following verifies the allocation, check times and reason for refusal.

```sh
set -eu
out=$(mktemp -d)
export TZ=UTC0
cc -std=c17 -Wall -Wextra -Werror -O2 ../scripts/run.c -o "$out/run"
tested=$(awk '$1=="commit" {print $2}' base.txt)
head=$(awk '$1=="parents" {print $3}' base.txt)
awk -F '\t' -v tested="$tested" -v head="$head" '
    function second(s) {
        sub(/[.][0-9]+Z$/,"Z",s)
        gsub(/[-:TZ]/," ",s)
        return mktime(s)
    }
    FILENAME==ARGV[1] {
        if(FNR!=1 || $3!="pull_request" || $4!=head || $5!=1 || $7!="completed" || $8!="success")exit 1
        run=$1
        created=second($6)
        total=$10
        next
    }
    FILENAME==ARGV[2] {
        if($2!=run || $3!=1 || $4!=head || $5!="completed" || seen[$1]++)exit 1
        if($7=="true" && $6=="success"){
            allocated++
            start[$1]=second($8)
            stop[$1]=second($9)
            if(start[$1]<created || stop[$1]<start[$1])exit 1
            runner_seconds+=stop[$1]-start[$1]
            job[$10]=$1
        }else if($7=="false" && $6=="skipped"){
            skipped++
            missing[$10]++
        }else exit 1
        next
    }
    FILENAME==ARGV[3] {
        if(!($1 in start) || check[$1]++ || $3!=tested || second($2)<start[$1] || second($2)>stop[$1])exit 1
        next
    }
    FILENAME==ARGV[4] {
        if($1!=25225502 || $3!=15368 || ($2 in app))exit 1
        app[$2]=$3
        next
    }
    {
        if(!($2 in app) || $1!=app[$2] || $3!=head || $4!="completed" || $5!="success" || result[$2]++)exit 1
        if(second($6)!=stop[job[$2]] || $7!="https://github.com/buster14a/buster/actions/runs/" run "/job/" job[$2])exit 1
    }
    END {
        if(length(seen)!=total || allocated!=6 || skipped!=19 || length(check)!=allocated ||
           missing["Wavefront gates"]!=1 || missing["Other hosts"]!=1 || length(app)!=2 || length(result)!=2 ||
           result["Integration qualification"]!=1 || result["Measurement storage policy"]!=1)exit 1
        print "allocated seconds",runner_seconds
        print "policy seconds",stop[job["Measurement storage policy"]]-created
        print "integration seconds",stop[job["Integration qualification"]]-created
    }
' run.tsv jobs.tsv checkout.tsv required.tsv checks.tsv
rc=0
"$out/run" "$tested" "$head" >"$out/stdout" 2>"$out/reason" || rc=$?
test "$rc" = 1
test ! -s "$out/stdout"
printf 'exit %d\n' "$rc" >> "$out/reason"
cmp "$out/reason" ineligible.txt
```
