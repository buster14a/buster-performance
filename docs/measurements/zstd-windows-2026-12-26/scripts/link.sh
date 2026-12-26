cd ~/buster-fast-bench/zstd-johnson
export EXCLUSIVE_OWNER=claude-zstd EXCLUSIVE_TITLE="zstd decoder rewrite" EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLnwZdwNCCaWwgrQhgon
X=~/buster-fast-bench/exclusive.sh
for v in main:dd18efec6b723d0709c509de16608b819b7015d5 head:da7b52a46cc18a84216f08667672110a3b064fd6; do n=${v%%:*}; c=${v##*:}; [ -d t-$n ] || git clone -q --filter=blob:none https://github.com/buster14a/buster t-$n; git -C t-$n fetch -q origin $c; git -C t-$n checkout -q $c; (cd t-$n; $X ./build.sh --config Release 2>&1 | tail -1; cp build/buster-ld ../ld-$n; $X ./build/compiler test-zstd 2>&1 | tail -1); done
$X ./pair zs 1500 2>&1; $X ./pair none 1500 2>&1; cmp /dev/shm/zj-main /dev/shm/zj-head && echo same output; rm -f /dev/shm/zj-*; sha256sum ld-main ld-head; echo finished
