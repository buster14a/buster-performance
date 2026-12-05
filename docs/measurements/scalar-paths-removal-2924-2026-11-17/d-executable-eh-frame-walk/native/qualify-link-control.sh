#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname -- "$0")"
export EXCLUSIVE_OWNER=Codex-3454
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454#issuecomment-7447039770
lock="$HOME/buster-fast-bench/exclusive.sh"
EXCLUSIVE_TITLE='Repeat the single-lane dynamic link with identical-binary controls' "$lock" timeout -k 5 75 bash measure-links-control.sh dynamic 1 > link-control-dynamic-1.log 2>&1
EXCLUSIVE_TITLE='Repeat the eight-lane static link with identical-binary controls' "$lock" timeout -k 5 75 bash measure-links-control.sh static 8 > link-control-static-8.log 2>&1
