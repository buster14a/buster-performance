#!/bin/bash
# usage: lock.sh SECONDS COMMAND...   one hold of the 9700X's lock for one command
S="$1"; shift
EXCLUSIVE_OWNER=claude-5672 EXCLUSIVE_TITLE="Compiler runtime dispatch: start check (M1)" EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5672" exec ~/buster-fast-bench/exclusive.sh timeout -k 5 "$S" "$@"
