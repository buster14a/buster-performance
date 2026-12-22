#!/bin/bash
# race: failures and wrong objects in N runs, by prefix, with shared (probe3) and private (probe4) directory descriptors
cd "$(dirname "$0")"; . ./common.sh; corpus musl; W=$T/race; rm -rf "$W"; mkdir -p "$W/ref" "$W/o"; cd "$W/ref"; "$D/bin/cc-base" "${MUSLF[@]}" "${FILES[@]}" || exit 1; cat $(ls *.o) | sha256sum > ../ref.sum; cd ../o
for b in cc-probe3 cc-probe4; do for p in 0 1 2 3 4 5 8 16; do f=0; w=0; for ((i=0;i<60;i++)); do if taskset -c 0 "$D/bin/$b" --jobs-probe 8 $p 4 32 1 "${MUSLF[@]}" "${FILES[@]}" > ../e.$b.$p.$i 2>&1; then rm ../e.$b.$p.$i; if ((i%6==0)); then cat $(ls *.o) | sha256sum | cmp -s - ../ref.sum || w=$((w+1)); fi; else f=$((f+1)); fi; done; echo "$b prefix $p: failed $f of 60, wrong objects $w of 10"; done; done
ls ..| grep '^e\.' | head -3; cat ../e.* 2>/dev/null | grep -o 'src/.*' | sort | uniq -c | sort -rn | head; cd /; rm -rf "$W"; echo end
