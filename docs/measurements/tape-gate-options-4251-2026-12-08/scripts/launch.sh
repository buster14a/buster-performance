#!/bin/bash
# launch.sh SLICE OPTION HEAD_COMMIT [run.sh|run-compile.sh] [MODE]: one series, detached, its log in ../SLICE/run.log.
cd "$(dirname "$0")"
mkdir -p "../$1"
export SLICE="$1" OPTION="$2" HEAD_COMMIT="$3" BASE_COMMIT=24439e297e6a415a85c6364bd31f3eb0daf294aa MODE="${5:-}"
nohup setsid "./${4:-run.sh}" > "../$1/run.log" 2>&1 < /dev/null &
echo "launched $1"
