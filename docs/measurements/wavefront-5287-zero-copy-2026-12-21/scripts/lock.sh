#!/usr/bin/env bash
# Run one command under the 9700X lock, with this session's owner lines.
export EXCLUSIVE_OWNER="claude-5287"
export EXCLUSIVE_TITLE="Wavefront SSE2 movups aggregate copies and zeroing (#5287)"
export EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnucMr72q9JR9im7TE8"
exec ~/buster-fast-bench/exclusive.sh "$@"
