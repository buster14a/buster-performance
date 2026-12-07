#!/bin/bash
mapfile -t a < /home/david/buster-fast-bench/3743-opencode-gbs/lists/musl1.args
exec /home/david/buster-fast-bench/3743-opencode-gbs/buster/build/compiler "${a[@]}"
