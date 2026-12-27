#!/bin/bash
# Keep the busy-process and settling diagnostics, both host snapshots and
# the whole run. A queue notice may quote a different session's entire job.
set -euo pipefail
export LC_ALL=C
awk '/^exclusive.sh: waiting for the 9700X, held by:/ {
         print "exclusive.sh: waiting for the 9700X (other holder omitted)"
         skip=1;next
     }
     /^exclusive.sh: / || /^command / {skip=0}
     /^command / {command=1}
     !skip {sub(/[ \t]+$/, "");print}
     END{exit !command}' "$1"
