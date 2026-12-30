#!/bin/bash
# bld.sh NAME [cc|wf...]: build the main checkout into bin/NAME
W=/tmp/claude-0/s/145364029889/scratchpad/w; n=$1; shift
/home/user/buster/research/wf0c-next/tools/build.sh /home/user/buster $W/bin/$n ${*:-cc}
