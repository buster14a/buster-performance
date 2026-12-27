# Check the archived pairs without running a compiler

Start in a directory under `runs/`. The logs keep each baseline's terminal gate, the
value fixture transcript, the separate checker and an independent observation. The gate's
elapsed seconds are incidental log output. They cannot price a new invariant.

- `pairs.tsv` comes from `pair.c` and the live objects. A 1 in a rejection column means
  that detector failed on the selected object. Use [the interpretation](README.md)
  to decide eligibility. Neither a changed hash nor a pair of passes establishes a miss.
- `probes.tsv` has the exit statuses and fresh C observations. `cwd_hits` counts logged
  firings in the source directory, including repeated tile builds. Only the single-source
  replay, whose bytes were compared with the captured input, supplies `replay_hits`.
  `references.tsv` records the independent probes on clean objects. `gcc-excerpt` means
  the exact excerpts in [the replay guide](REPLAY.md), for the three source files
  whose other declarations or cases GCC rejected. See `logs/gcc.txt`.
- `clean.jsonl` is the entire base checker record. `targets.tsv` stores each variant ID,
  a tab and its one selected checker record. The other 229 lines are identical to the
  base with the producer hash changed. Replacing the standalone checker hash by the
  gate-built checker's recovers a second complete run. The two SHA-256 columns are over
  the original JSONL files including their final newline. The build-rejection control
  has no object, producer or checker record.
- `tools.sha256` covers the local binaries, control inputs, probes and each private
  source file generated from `seeds.tsv`. No binary is needed for the checks below.

The following commands reconstruct both raw records for each row and check the digests,
object and producer identities, uniqueness, mode, absence of fallbacks and rejection count.
They use a temporary directory retained for inspection.

```sh
set -euo pipefail
export LC_ALL=C
out=$(mktemp -d)
base=$(awk '$1=="base"{print $11}' pairs.tsv)
tool=$(awk '$2=="build/wf_objcheck"{print $1}' tools.sha256)
other=$(awk '$2=="controls/wf_objcheck"{print $1}' tools.sha256)
test -n "$base" && test -n "$tool" && test -n "$other"
awk '$2 ~ /-wf[.]o$/ {print $2,$1}' ../../clean.sha256 | sort > "$out/inputs"
test "$(wc -l < "$out/inputs")" = 230
tail -n +2 pairs.tsv | while read -r id obj hits changed gate fail rule total seen digest prod raw; do
    awk -v id="$id" '$1==id {print substr($0,length(id)+2)}' targets.tsv > "$out/target"
    if test "$id" != base; then test "$(wc -l < "$out/target")" = 1; fi
    sed "s/$base/$prod/g" clean.jsonl |
        awk -v file="$obj" -v alt="$out/target" '
            index($0, "\"object\":\"" file "\"") {
                if ((getline line < alt) != 1) exit 2
                print line
                next
            }
            {print}' > "$out/$id.jsonl"
    echo "$raw  $out/$id.jsonl" | sha256sum -c -
    sed "s/$tool/$other/g" "$out/$id.jsonl" > "$out/$id.alt"
    raw_alt=$(awk -v id="$id" '$1==id {print $8}' probes.tsv)
    echo "$raw_alt  $out/$id.alt" | sha256sum -c -
    awk -v obj="$obj" -v sha="$digest" '$1==obj {$2=sha} {print}' "$out/inputs" > "$out/expected"
    jq -r '.object + " " + .object_sha256' "$out/$id.jsonl" | sort | diff -u "$out/expected" -
    jq -se --arg p "$prod" --arg t "$tool" --arg f "$obj" --arg r "$rule" \
           --argjson n "$fail" --argjson fn "$total" --argjson seen "$seen" '
        length == 230 and (map(.object)|unique|length) == 230 and
        (map(.functions)|add) == $fn and (map(.checked)|add) == $seen and
        (map(select(.verdict=="fail"))|length) == $n and
        all(.[]; .producer_sha256==$p and .tool_sha256==$t and .mode=="O0" and
            .fallbacks==[] and
            ((.verdict=="pass" and .first_failure==null and .functions==.checked) or
             (.verdict=="fail" and .object==$f and .first_failure.rule==$r)))' \
        "$out/$id.jsonl" >/dev/null
done
```
