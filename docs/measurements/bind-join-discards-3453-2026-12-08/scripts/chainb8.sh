#!/bin/bash
# The final gate on main f66a3e91: fb1 (main with the de-aliased benchmark and its discards' rows), fb2 (fb1 with the
# join's view on a cache line's boundary, the fair base) and fh (the pull request's head); gate gb7, three rounds.
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainb8.status
M=f66a3e91b7eaa486f727fb470affb929bee17b45
./mkb.sh fb1 $M fb1.patch
./mkb.sh fb2 $M bb5.patch
./mkb.sh fh $M fh.patch
if [ "$(cat mkb-fb1.status)" = ok ] && [ "$(cat mkb-fb2.status)" = ok ] && [ "$(cat mkb-fh.status)" = ok ]; then
    ./gateb.sh gb7 3 fb1 fb2 fh > gateb-gb7.log 2>&1
fi
echo done > chainb8.status
