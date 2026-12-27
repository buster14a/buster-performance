# a stranger's daemon takes over each socket, so the client that stands alone still links when its own daemon has ended: what does receipt check say of the report?
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH BUSTER_LINKER_INPUTS=$S/lkinputs
rm -rf $S/iso; mkdir -p $S/iso/old; git -C $S/receipt archive 3dde9896b tools src | tar -xf - -C $S/iso/old; clang -O2 -w $S/iso/old/tools/wavefront/wf_bench.c -o $S/iso/bench-old -lm; clang -std=gnu17 -O2 -w $S/iso/old/tools/ci/receipt.c -o $S/iso/receipt-old
cp $S/receipt/build/wf_bench $S/iso/bench-new; cp $S/receipt/build/receipt $S/iso/receipt-new
cd /home/user/wt-mod2; B=$(git rev-parse mod2-soon); BT=$(git rev-parse 'mod2-soon^{tree}'); T=$(git rev-parse 'wip/mod2^{tree}')
taker() { # until it is told to stop: puts its own daemon in the place of each new one
  cd $S/iso; while [ ! -e $S/iso/stop ]; do for s in $(pgrep -af -- '--daemon --socket' | grep -v stranger-ld | grep -o -- '--socket .*' | cut -d' ' -f2); do [ -S $s ] && [ ! -e $S/iso/$(echo $s | tr / _) ] && { : > $S/iso/$(echo $s | tr / _); sleep 0.3; rm -f $s; $S/iso/stranger-ld --daemon --socket $s > /dev/null 2>&1 & echo $! >> $S/iso/pids; }; done; sleep 0.05; done; }
cp build/same/base.out/buster-ld $S/iso/stranger-ld
for w in old new; do
  rm -f $S/iso/stop $S/iso/pids $S/iso/_*; taker & K=$!
  $S/iso/bench-$w --linker outputs build/same $S/arrive2/run > $S/iso/linked-$w.report 2> $S/iso/linked-$w.err; echo "$w tool: exit $?, $(grep -c 'linked .* same' $S/iso/linked-$w.report) same; its last line: $(tail -1 $S/iso/linked-$w.report)"
  : > $S/iso/stop; wait $K; for p in $(cat $S/iso/pids 2>/dev/null); do kill $p; done
done
for w in good old new; do for r in old new; do
  rm -rf $S/iso/record; cp -r $S/e2e/record $S/iso/record; [ $w = good ] || cp $S/iso/linked-$w.report $S/iso/record/linked.report
  $S/iso/receipt-$r make $S/iso/record mod2-soon mod2-renamed names.patch wip/mod2 > /dev/null 2>&1
  $S/iso/receipt-$r check $S/iso/record --base-commit $B --base-tree $BT --tree $T --root . > $S/iso/check-$w-$r.txt 2>&1
  echo "report of the $w tool, $r receipt: $(grep 'required results' $S/iso/check-$w-$r.txt | cut -c10-60); about linked.report: $(grep 'linked' $S/iso/check-$w-$r.txt | grep -v 'linked  ' | head -2 | cut -c1-120 | tr '\n' ';')"
done; done
