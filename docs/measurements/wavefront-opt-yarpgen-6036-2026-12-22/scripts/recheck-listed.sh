S=/tmp/claude-0/s/358733281700/scratchpad; cd /home/user/buster; grep -P "^$1\t" tests/wavefront/opt_exec/yarpgen_known.tsv > $S/k$1
echo "$1 $($S/wfd2 yarpgen --jobs 1 --seeds $1 --known $S/k$1 --yarpgen build/yarpgen-gcc/yarpgen --wf-cc build/buster-wf-cc --wf-opt build/buster-wf-opt --objcheck build/wf_objcheck --dir $S/v$1 | grep 'known failures')"
