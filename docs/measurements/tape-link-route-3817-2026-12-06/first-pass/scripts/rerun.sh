#!/bin/bash
# rerun.sh: after run.sh, hello again with a cache directory a build (link-job.sh's XDG_CACHE_HOME). run.sh timed
# hello, pair and lua with link-job-shared-cache.sh, where both builds used ~/.cache/buster: only hello's commands by
# --lanes 2, 4 and 8 and by default are the full pipeline's link by both builds, so only they paid for each other's
# snapshot. That pass of hello is kept as results/link-shared-cache/hello.
cd "$(dirname "$0")/.."
. scripts/common.sh
until grep -q run-done run.log; do sleep 20; done
mkdir -p results/link-shared-cache
mv results/link/hello results/link-shared-cache/hello
scripts/link-job.sh hello ${ROUNDS:-11}
echo rerun-done
