#!/usr/bin/env bash
# Run one command under the 9700X lock, with this session's owner lines.
export EXCLUSIVE_OWNER="claude-5673"
export EXCLUSIVE_TITLE="Buster kernel/page fault analysis (#5673)"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5673"
exec ~/buster-fast-bench/exclusive.sh "$@"
