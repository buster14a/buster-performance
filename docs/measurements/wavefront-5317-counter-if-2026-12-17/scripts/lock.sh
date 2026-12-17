#!/usr/bin/env bash
# One command under the 9700X lock, with this session's owner lines.
export EXCLUSIVE_OWNER="claude-5317"
export EXCLUSIVE_TITLE="Wavefront #5317: __COUNTER__ in #if/#elif (PR #5334) main-vs-head timing"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/pull/5334"
exec ~/buster-fast-bench/exclusive.sh "$@"
