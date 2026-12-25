#!/bin/bash
# pack-sweep.sh DIR OUT: a sweep's manifest, run log and raw samples, one archive a corpus (each stays under 64 KiB)
d=$1; o=$2; mkdir -p "$o"; cp "$d/manifest" "$o/"; xz -9e -c "$d/run.log" > "$o/run.log.xz"
for u in $(ls "$d/raw" | sed 's/^p[0-9]*-//; s/[-.].*//' | sort -u); do (cd "$d/raw" && tar cf - p*-$u*) | xz -9e > "$o/raw-$u.tar.xz"; done
