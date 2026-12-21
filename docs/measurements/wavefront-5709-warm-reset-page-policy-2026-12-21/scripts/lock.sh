#!/bin/bash
# usage: lock.sh COMMAND... ; runs COMMAND under the 9700X lock, held for that one run
export EXCLUSIVE_OWNER="claude-5709" EXCLUSIVE_TITLE="Wavefront: keep the source arena's page policy across a warm reset (#5709)" EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5709"
exec ~/buster-fast-bench/exclusive.sh "$@"
