#!/usr/bin/env bash
# Run one command under the 9700X lock, with this session's owner lines.
export EXCLUSIVE_OWNER="claude-5266"
export EXCLUSIVE_TITLE="GitHub issue #5266: wf_bench --pair by state"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5266"
exec ~/buster-fast-bench/exclusive.sh "$@"
