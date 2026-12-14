#!/bin/bash
# probe-all.sh TREE: probe.sh for each construct, the lock taken for each.
. "$(dirname "$0")/common.sh"
for c in spec: star: cast: decl: comma:-w dots:-w main:-w; do
    $LOCK timeout -k 10 300 $W/probe.sh $1 ${c%%:*} ${c#*:}
done
