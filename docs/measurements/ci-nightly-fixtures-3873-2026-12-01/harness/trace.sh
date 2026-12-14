#!/bin/bash
# Runs a fixture script (default tests/ci/nightly-fixtures.sh) from the buster checkout in the current directory, with a
# timestamped xtrace of its top-level shell (not of the scripts it starts) in $PROF_DIR/xtrace.log. Further arguments
# go to the fixture, e.g. `trace.sh tests/ci/nightly-observe.sh --glue-only`. Bash ignores PS4 from the environment
# when run as root, so it is set here, and the fixture is sourced.
fixture=${1:-tests/ci/nightly-fixtures.sh}
shift || true
exec 9> "$PROF_DIR/xtrace.log"
BASH_XTRACEFD=9
PS4='+${EPOCHREALTIME} ${LINENO} ${FUNCNAME[0]:-main} ${BASH_LINENO[*]} '
set -x
source "$fixture"
