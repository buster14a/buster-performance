#!/bin/bash
# Reconstruct the frozen source trees outside the record. Merge each
# directory into a work area with buster/ and bin/ from control/build.sh.
set -euo pipefail
here=$(dirname "$(realpath "$0")")
mkdir -p "$1"
out=$(realpath "$1")
tree=docs/measurements/language-l0-2026-12-25
revisions=(
    1abae84c64383d04a3fd45421b7d976ad7c44105
    489cea06d99c0daaa4a7e4ea7e1e35c9cbfe1bfd
    7b88d714f4549b57e8e4f8d5a40d7217ea61fb60
    f717affb222baa222ce203f153b7d7499805cec9
    a8561e754b7179199b120aefd1c50d5dbc1a0f02
    17c57ece7cc2eadd28874242d2452a736186756e
    05e83265feecc3cd060195b22f4c0218ca1a44a7
)
for index in "${!revisions[@]}"; do
    arm=scan$((index+1))
    mkdir "$out/$arm"
    git -C "$(git -C "$here" rev-parse --show-toplevel)" archive "${revisions[index]}:$tree" control text | tar x -C "$out/$arm"
    if [[ $arm = scan2 ]]; then
        # The second oracle binary predates the --two test option. This
        # only affects the test executable. No timed source changed.
        sed -i '281,290d;291s/else if/if/' "$out/$arm/text/test.c"
        # verify.sh was added with --two.
        mv "$out/$arm/text/verify.sh" "$out/$arm/verify.sh"
    fi
    receipt=$arm
    case "$arm" in
        scan4|scan5) receipt=scan45 ;;
        scan6|scan7) receipt=scan67 ;;
    esac
    (
        cd "$out/$arm"
        sha256sum control/{places.sh,count.h} text/*.[ch] text/*.sh |
            while IFS= read -r line; do grep -Fqx "$line" "$here/results/$receipt.build.txt"; done
    )
done
