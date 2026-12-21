#!/usr/bin/env bash
# Run one command under the 9700X lock, with this session's owner lines.
export EXCLUSIVE_OWNER="claude-5443"
export EXCLUSIVE_TITLE="Wavefront lowerer recursion as explicit stacks (#5443)"
export EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnuZhrbEzhBsdGRHFgw"
exec ~/buster-fast-bench/exclusive.sh "$@"
