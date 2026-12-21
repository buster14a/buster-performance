#!/usr/bin/env bash
# lock.sh COMMAND...: one hold of the 9700X lock for COMMAND.
EXCLUSIVE_OWNER=claude-5704 EXCLUSIVE_TITLE="Spelled literals decode from source text that left L2: count, prefetch and vector decode A/B (wavefront, buster#5704)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5704 exec ~/buster-fast-bench/exclusive.sh "$@"
