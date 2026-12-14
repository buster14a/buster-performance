#!/usr/bin/env bash
# sweeps.sh: the sweep again under other options
cd -- "$(dirname -- "$0")"
PROBE_FLAGS="-Wall" ./sweep.sh wall.tsv
PROBE_FLAGS="-g -w" ./sweep.sh g.tsv
PROBE_MODE=-S PROBE_FLAGS="-w" ./sweep.sh s.tsv
PROBE_FLAGS="-w -fPIC" ./sweep.sh pic.tsv
PROBE_FLAGS="" ./sweep.sh plain.tsv
echo done > sweeps.done
