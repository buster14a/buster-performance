#!/usr/bin/env bash
# Run one command under the 9700X lock, with this session's owner lines.
export EXCLUSIVE_OWNER="claude-ceiling-4961"
export EXCLUSIVE_TITLE="High-throughput C compiler architecture (#4961)"
export EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnwEK6pPaWJmzAHSRKc"
exec ~/buster-fast-bench/exclusive.sh "$@"
