#!/usr/bin/env bash
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh
"$CLANG" -O2 -o proto/strip proto/src/strip.c || exit 1
for c in sqlite shell; do
  args_for $c "$T/s.o"; n=${#ARGS[@]}; in="${ARGS[$((n-3))]}"; fl=("${ARGS[@]:0:$((n-3))}")
  mkdir -p "$T/strip"; cp "$(dirname "$in")"/*.h "$T/strip/" 2>/dev/null
  proto/strip "$in" "$T/strip/one.c" 1; proto/strip "$in" "$T/strip/two.c" 2
  for f in "$in" "$T/strip/one.c" "$T/strip/two.c"; do for b in main skip; do echo "$(basename $f) $b: $(taskset -c 2 "$D/bin-$b/buster-wf" --perf-stages 5 "$f" "$T/s.o" "${fl[@]}" 2>&1 | awk '/^Pass 2/{exit} /^(READ|LEX|INTERN|PP|STRUCT|FUNC_BODY|SUM_STAGES)/{printf "%s %.2f/%.2f/%.0f  ", $1, $2, $3, $6}')"; done; done
done
rm -rf "$T/strip" "$T/s.o"
