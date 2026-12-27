#!/bin/bash
S=/tmp/claude-0/s/807251852245/scratchpad; R=$S/e2e/record
export BUSTER_LINKER_INPUTS=$S/lkinputs PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
cd /home/user/wt-mod2 || exit 1
build/bench --linker outputs build/same $S/arrive2/run > $R/linked.report 2> $S/e2e/linked.err; echo "mod 2: exit $?, $(grep -c 'linked .* same' $R/linked.report) same"
# planted: the head's linker writes one byte more
rm -rf $S/e2e/planted && mkdir -p $S/e2e/planted && cp -r build/same/base.out build/same/head.out $S/e2e/planted/
mv $S/e2e/planted/head.out/buster-ld $S/e2e/planted/head.out/real-ld
# (the harness copies it, so it names the real one by its whole path; a daemon is the real one)
cat > $S/e2e/planted/head.out/buster-ld <<EOS
#!/bin/bash
real=$S/e2e/planted/head.out/real-ld
EOS
cat >> $S/e2e/planted/head.out/buster-ld <<'EOS'
[ "$1" = --daemon ] && exec "$real" "$@"
"$real" "$@"; r=$?
while [ $# -gt 0 ]; do [ "$1" = -o ] && printf x >> "$2"; shift; done
exit $r
EOS
chmod +x $S/e2e/planted/head.out/buster-ld
build/bench --linker outputs $S/e2e/planted $S/arrive2/run > $S/e2e/planted.txt 2>&1; echo "planted: exit $?"; grep 'linked\|differ' $S/e2e/planted.txt | awk '{print $NF, $(NF-1)}' | sort | uniq -c
