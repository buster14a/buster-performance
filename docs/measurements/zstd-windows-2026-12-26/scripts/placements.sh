cd ~/buster-fast-bench/zstd-johnson
export EXCLUSIVE_OWNER=claude-zstd EXCLUSIVE_TITLE="zstd decoder: plain links at matched pads (#6478)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6478
X=~/buster-fast-bench/exclusive.sh
for p in 528 1584 2640; do for n in main head; do git -C t-$n checkout -q -- .; sed -i "1i __asm__(\".text\\\\n.skip $p,0xcc\\\\n\");" t-$n/src/buster/compiler/buster_ld.c; (cd t-$n; $X ./build.sh --config Release 2>&1 | tail -1; cp build/buster-ld ../ld$p-$n); git -C t-$n checkout -q -- .; done; done
cp ld-main ld0-main; cp ld-head ld0-head
for lanes in "" "--lanes 1"; do for p in 0 528 1584 2640; do echo "pad $p lanes [$lanes]"; LANES="$lanes" $X ./pairp none 2000 $p 2>&1 | grep pairs; done; done
sha256sum ld*-main ld*-head; echo finished
