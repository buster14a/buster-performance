#!/usr/bin/env bash
# Hand-computed shadow: one waiting sweep (3 to 22 s), one CI job, one
# vanished waiter, a delayed rename, a collapsed owner write and a pending request.
set -euo pipefail
export LC_ALL=C
bash synthetic.sh edges-test
(
    cd edges-test
    awk '$2=="locks" && $3-$1!=1000000 {exit 1}' trace
    ../kernel trace extra edges 60 early-other.tsv activity.log >coverage
    ../metrics <holds.tsv >service.tsv
    ../admission <holds.tsv >admission.tsv
    awk '$3==8 && $4=="blocked" && $5==17.004 && $7==$5 && $9==$5 && !$8 && !$10 {n++} END {exit n!=1}' admission.tsv
    printf 'run\tjob\tstart_s\tend_s\tresult\n42\t43\t1999\t2022\tsuccess\n' >jobs.tsv
    ../hooks 60 <holds.tsv >ci.tsv
    awk '$1==1 && $6==2.51 && $11==0.5 && $15==42 && $16==43 {n++} END {exit n!=1}' ci.tsv
    grep -q 'holds=4 irregular=0 extra_clear=0 peak_M_waiters=2/2 duplicates=1/1' coverage
    grep -q 'corroborated clears=1 duplicate sets=1' coverage
    grep -q 'recovered before release=1 unpaired auxiliary events=0' coverage
    awk '$1==1 && $4=="I" && $10==0.5 {n++}
         $1==2 && $4=="A" && $11==1 && $12==1 && $15=="blocked" && $24==18.989 && $25==19.021 {n++}
         $1==3 && $4=="L" && $15=="direct" {n++}
         $1==4 && $4=="U" && $13==0 {n++}
         END {exit n!=4}' holds.tsv
    awk '$1=="P" && $4==4 && $5=="lost" {n++}
         $1=="P" && $4==6 && $5=="pending" && $14==12.989 && $15==-1 {n++}
         END {exit n!=2}' requests.tsv
    awk '$1=="S" && $2==18.989 && $6==$2 {n++} END {exit n!=1}' exposure.tsv
    awk '$1==26.99 && $2=="r" && $5==2 && $6==27.05 {n++} END {exit n!=1}' events.tsv
    # Short coverage and inconsistent states must not emit a valid result.
    status=0
    ../kernel trace extra edges 65 early-other.tsv activity.log >/dev/null 2>&1 || status=$?
    test "$status" -eq 2
    sed 's/M-3 M-3/M-3 M+3/' trace >conflict
    status=0
    ../kernel conflict extra edges 60 early-other.tsv activity.log >/dev/null 2>&1 || status=$?
    test "$status" -eq 2
)
echo 'Synthetic handoff and censoring checks passed'
