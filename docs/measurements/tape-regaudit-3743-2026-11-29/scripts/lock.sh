#!/bin/bash
# lock.sh COMMAND...: one run under the 9700X's lock, with this session's owner line.
export EXCLUSIVE_OWNER=claude-3743-regaudit
export EXCLUSIVE_TITLE="Tape generator register audit (#3743)"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/3743#issuecomment-7263186990"
exec ~/buster-fast-bench/exclusive.sh "$@"
