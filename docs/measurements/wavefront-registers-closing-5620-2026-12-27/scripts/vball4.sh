T=/tmp/claude-0/s/038137940478/scratchpad/c75; S="1 2 3 4 5 6 7 8 9 10 11 12"
for a in T Q; do bash $T/vbuild.sh $a $T/opt-v3$a "$S" $T/vb/plain; bash $T/vbuild.sh $a $T/opt-v3$a "$S" $T/vb/seeded stores; done; ls $T/vb/plain | wc -l; ls $T/vb/seeded | wc -l
(cd $T/vb && tar -c seeded plain | zstd -q -3 -T4 > $T/vb3.tar.zst); rm -f /dev/shm/vb.part.*; split -b 12M -d $T/vb3.tar.zst /dev/shm/vb.part.
timeout 60 tailscale ssh david@benchpress 'cd ~/buster-fast-bench/claude-6075-run && mv out out.second; mkdir -p in out && rm -rf seeded plain && ls'
for f in /dev/shm/vb.part.*; do for try in 1 2 3; do timeout 200 tailscale ssh david@benchpress "cat > ~/buster-fast-bench/claude-6075-run/in/$(basename $f)" < $f; h=$(sha256sum < $f | cut -c1-16); [ "$(tailscale ssh david@benchpress "sha256sum < ~/buster-fast-bench/claude-6075-run/in/$(basename $f) | cut -c1-16")" = $h ] && break; done; echo "$(basename $f) sent"; done
tailscale ssh david@benchpress 'cd ~/buster-fast-bench/claude-6075-run && cat in/vb.part.* | zstd -dc | tar -x && rm -r in && cat > go.sh <<"E2"
cd ~/buster-fast-bench/claude-6075-run; rm -f go.done go.log
h() { EXCLUSIVE_OWNER=claude-6075-run EXCLUSIVE_TITLE="Register design: all steps" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5620 ~/buster-fast-bench/exclusive.sh timeout -k 5 118 bash hold-v.sh "$@"; echo "$* $?" >> go.log; }
A="1 2 3 4 5 6 7 8 9 10 11 12"; h seeded 3 "$A" T Q; h plain 3 "$A" T Q; h seeded 3 "$A" T Q; h plain 3 "$A" T Q; echo done > go.done
E2
setsid nohup bash go.sh > /dev/null 2>&1 < /dev/null & sleep 1; ls ~/buster-fast-bench/claude-6075-run/seeded | wc -l; pgrep -af exclusive.sh | grep -vc pgrep'
echo started; rm -f /dev/shm/vb.part.*
until [ "$(tailscale ssh david@benchpress 'cat ~/buster-fast-bench/claude-6075-run/go.done 2>/dev/null')" = done ]; do sleep 90; done; mkdir -p $T/out4; for k in seeded plain; do tailscale ssh david@benchpress "cat ~/buster-fast-bench/claude-6075-run/out/$k.txt" > $T/out4/$k.txt; done; tailscale ssh david@benchpress "cat ~/buster-fast-bench/claude-6075-run/go.log"
