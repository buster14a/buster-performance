#!/bin/bash
# inputs.sh: stages wf_gates' inputs as the 9700X campaign's step does (tools/ci/fetch-wavefront.sh of the fix's tree,
# the host's pinned corpus linked), inside one hold of the lock.
set -u
cd "$(dirname "$0")"
. ./common.sh
rm -rf -- inputs
BUSTER_WAVEFRONT_CORPUS_SOURCE=$corpus bash head/tools/ci/fetch-wavefront.sh "$PWD/inputs" > inputs.log 2>&1
status=$?
echo "fetch-wavefront.sh exit $status" >> inputs.log
exit $status
