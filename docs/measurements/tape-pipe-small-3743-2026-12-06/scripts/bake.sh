#!/bin/bash
# bake.sh NAME: T/bin/NAME.link (sent by ship.sh) baked under the lock into T/bin/NAME.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1
cd $T/bin
$LOCK timeout -k 5 120 ./$name.link bake-tables $name.partial --stage-pie
echo "bake $name status $?"
if [ -f $name.partial ]; then mv $name.partial $name; else cp $name.link $name; fi
rm -f $name.link
ls -la $name
