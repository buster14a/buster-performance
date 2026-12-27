#!/bin/sh
# One short smoke test on Colab through Google's CLI: ./run.sh [G4|H100|A100|L4|T4] [oauth2|adc]
# It prints the balance before and after, and the hourly rate while the VM is up, and always releases the VM.
# It refuses to start below 50 units, or if the account already has a VM (whose use would be in the rate).
set -eu
cd "$(dirname "$0")"
gpu=${1:-G4}
auth=${2:-adc}
name=buster-smoke
started=0

c()
{
    timeout "${LIMIT:-120}" colab --auth="$auth" "$@"
}

release()
{
    status=$?
    trap - EXIT INT TERM
    if [ $started = 1 ]; then
        c stop -s $name || c stop -s $name || true
        echo "== After the release"
        c usage || true
        left=$(c sessions 2>&1) || true
        echo "$left"
        if ! echo "$left" | grep -q 'No active sessions'; then
            echo "WARNING: a VM may still be up and using units: colab sessions; colab stop -s $name" >&2
            status=1
        fi
    fi
    exit $status
}
trap release EXIT
trap 'exit 130' INT TERM

./build.sh
echo "== Before"
usage=$(c usage)
echo "$usage"
# The CLI shows three fields of this response. The others may say which GPUs the account may use. Only the
# response's body is kept, because the log also has the request's headers.
c --logtostderr usage 2>&1 >/dev/null | sed -n 's/.*Response Body: //p' | grep -o '"[a-zA-Z]*[eE]ligible[a-zA-Z]*":[^]]*]' || true
echo "$usage" | awk '/^Current balance:/ { b = $3; seen = 1 } /^Active assignments:/ { a = $3 }
    END { if (!seen || b < 50 || a != 0) { print "refused: needs 50 units and no active VM" > "/dev/stderr"; exit 1 } }'

started=1
LIMIT=300 c new -s $name --gpu "$gpu"
echo "== While $gpu is up"
c usage
for file in kernel.ptx kernel.c smoke.c; do
    c upload -s $name $file /content/$file
done
LIMIT=300 c exec -s $name -f smoke.py
c usage
