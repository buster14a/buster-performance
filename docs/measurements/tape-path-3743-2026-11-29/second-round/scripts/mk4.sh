#!/bin/bash
cd "$(dirname "$0")"
for v in "$@"; do ./mk.sh $v || exit 1; done
