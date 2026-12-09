#!/bin/bash
cd ~/buster-fast-bench/4250-claude
until grep -q setup-done setup.log; do sleep 20; done
./measure.sh > measure.log 2>&1
