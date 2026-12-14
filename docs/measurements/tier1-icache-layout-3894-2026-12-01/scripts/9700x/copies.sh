#!/usr/bin/env bash
# copies.sh SUFFIX NAMES...: fresh copies of each exe/st-NAME-sN as exe/st-NAMESUFFIX-sN (new files, so new page-cache
# pages), checked by cmp.
. $(dirname $0)/common.sh
cd $W/exe || exit 1
suffix=$1; shift
for t in "$@"; do for f in st-$t-s*; do n=${f#st-$t-s}; cp $f st-$t$suffix-s$n && cmp -s $f st-$t$suffix-s$n || echo "copy $f failed"; done; done
