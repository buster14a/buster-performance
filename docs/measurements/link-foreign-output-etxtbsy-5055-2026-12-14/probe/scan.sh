#!/bin/sh
# Reads every process's stat and statm without end, as ps or a monitoring agent does.
while :; do cat /proc/[0-9]*/stat /proc/[0-9]*/statm > /dev/null 2>&1; done
