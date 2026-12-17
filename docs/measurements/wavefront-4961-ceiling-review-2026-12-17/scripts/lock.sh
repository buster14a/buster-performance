#!/usr/bin/env bash
# Run one command under the 9700X lock, with this session's owner lines.
export EXCLUSIVE_OWNER="claude-5219-review"
export EXCLUSIVE_TITLE="Review of buster #5213-#5219 (wavefront ceiling issues)"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5219"
exec ~/buster-fast-bench/exclusive.sh "$@"
