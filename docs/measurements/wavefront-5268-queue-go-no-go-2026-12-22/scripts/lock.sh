#!/bin/bash
export EXCLUSIVE_OWNER=claude-5268-queue EXCLUSIVE_TITLE="Wavefront: go/no-go for one queue feeding eight forked workers (#5268)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5268
exec ~/buster-fast-bench/exclusive.sh "$@"
