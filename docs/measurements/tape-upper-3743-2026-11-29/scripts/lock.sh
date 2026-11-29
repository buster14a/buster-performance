#!/bin/bash
# lock.sh COMMAND...: one run under the 9700X's lock, with this session's owner line.
export EXCLUSIVE_OWNER=claude-3743-upper
export EXCLUSIVE_TITLE="Tape path: 32-bit unsigned values mixed with long (#3743)"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/3743#issuecomment-7263683498"
exec ~/buster-fast-bench/exclusive.sh "$@"
