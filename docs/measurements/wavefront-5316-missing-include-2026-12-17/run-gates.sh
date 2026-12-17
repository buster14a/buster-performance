#!/bin/sh
cd ~/buster-fast-bench/5325-claude
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates && ./build/wf_gates --ctest /home/david/buster-fast-bench/4961-fable52/corpora/ctest --lua /home/david/buster-fast-bench/4961-fable52/corpora/lua-src --lua-scripts /home/david/buster-fast-bench/4961-fable52/corpora/lua --rad /home/david/buster-fast-bench/4961-fable52/corpora/rad
