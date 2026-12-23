E=/tmp/claude-0/s/230430919629/scratchpad/e2e-final.8LYNi2
export FAKE_HOME=$E/home REAL=$E/real PATH=$E/bin:$PATH BUSTER_SWEEP_LOCK=env BUSTER_SWEEP_PAUSE=0 LC_ALL=C
mk() { # NAME SETTINGS : a new sweep's directory
  mkdir "$E/$1" && mkdir -p "$E/$1/wavefront-inputs/corpus" "$E/$1/wavefront-inputs/raddebugger/src"; echo x > "$E/$1/wavefront-inputs/corpus/a.c"; echo y > "$E/$1/wavefront-inputs/raddebugger/src/b.c"
  for a in base head; do for p in 0 528 1056 1584 2112 2640 3168 3696; do mkdir -p "$E/$1/$a/p$p"; echo $a$p > "$E/$1/$a/p$p/buster-wf-cc"; done; done; cp "$E/wf_bench" "$E/$1/"
  ( cd "$E/$1"; { echo "$2"; sha256sum wf_bench base/*/buster-wf-cc head/*/buster-wf-cc; find -L wavefront-inputs -path 'wavefront-inputs/raddebugger/*' -prune -o -type f -print0 | sort -z | xargs -0 sha256sum | sha256sum | sed 's/-$/wavefront-inputs/'; } > manifest )
}
go() { build/wf_bench.new --sweep send "$E/$1" me "a title" https://x | tail -1; for i in $(seq 40); do sleep 0.25; build/wf_bench.new --sweep report "$E/$1" > "$E/$1.out" 2>&1; r=$?; [ $r != 3 ] && break; grep -q stopped "$E/$1.out" && break; done; echo "report: exit $r"; }
t() { n=$1; shift; ( export CALLS=$E/$n.calls "$@"; go $n ) > "$E/$n.go"; echo "$n: $(tail -1 "$E/$n.go") | runs of --corpora: $(cat "$E/$n.calls" 2>/dev/null | wc -l) | $(tail -1 "$E/$n.out" | cut -c1-90)"; }
dir() { echo "$E/home/buster-fast-bench/me-sweep-$(sha256sum < "$E/$1/manifest" | cut -c1-16)"; }
