#!/usr/bin/env bash
# Run one command under the 9700X lock, with this session's owner lines.
export EXCLUSIVE_OWNER="claude-replay-bound"
export EXCLUSIVE_TITLE="Replay bound of the wavefront body on current main (#4961)"
export EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLnwjM63khfSb9y9Fx8c"
exec ~/buster-fast-bench/exclusive.sh "$@"
