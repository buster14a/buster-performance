#!/bin/bash
# usage: lock.sh TITLE COMMAND...
T="$1"; shift
EXCLUSIVE_OWNER=4961-session EXCLUSIVE_TITLE="$T" EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/4961" exec ~/buster-fast-bench/exclusive.sh "$@"
