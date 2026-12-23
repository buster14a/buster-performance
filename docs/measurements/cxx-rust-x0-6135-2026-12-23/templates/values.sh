#!/bin/bash
# The reader's answers for values.cpp against clang's. usage: GEN=GENERATED values.sh X0_CXX KEY.so READ_CHECK WORK
here=$(cd "$(dirname "$0")" && pwd)
cxx=$1 plugin=$2 check=$3 work=$4
mkdir -p "$work"
X0_STD=c++17 X0_TAPE=$work/values.tape "$cxx" -nostdinc -include "$GEN/delta-c++17.h" -c "$here/values.cpp" -o /dev/null > /dev/null || exit 2
X0_KEY=$work/values.key clang++ -std=c++17 -nostdinc -nostdinc++ -w -fplugin="$plugin" -fsyntax-only "$here/values.cpp" || exit 2
"$check" check "$work/values.tape" "$work/values.got" 2> /dev/null
python3 -I "$here/answers.py" values "$work/values.tape" "$work/values.key" "$work/values.got"
python3 -I "$here/answers.py" values "$work/values.tape" "$work/values.key" "$work/values.got" every
