#!/usr/bin/env bash
# usage: groups.sh MODE FILELIST   MODE=inc (blank + #include lines) or incdef (+ #define/#undef lines)
# prints: units with a block, distinct keys (dir + block bytes), group-size histogram, the largest groups
mode="$1"; list="$2"
while read -r f; do
  d=$(dirname "$f")
  blk=$(awk -v mode="$mode" '
    { line=$0 }
    line ~ /\\$/ { exit }
    line ~ /^[ \t]*$/ { out = out line "\n"; next }
    line ~ /^#[ \t]*include[ \t]*[<"]/ { out = out line "\n"; n++; next }
    mode == "incdef" && line ~ /^#[ \t]*(define|undef)[ \t]/ && line !~ /\/\*|\/\// { out = out line "\n"; next }
    { exit }
    END { if (n > 0) printf "%s", out }' "$f" | sha256sum | cut -c1-16)
  has=$(awk -v mode="$mode" '
    $0 ~ /\\$/ { exit }
    $0 ~ /^[ \t]*$/ { next }
    $0 ~ /^#[ \t]*include[ \t]*[<"]/ { n++; next }
    mode == "incdef" && $0 ~ /^#[ \t]*(define|undef)[ \t]/ && $0 !~ /\/\*|\/\// { next }
    { exit }
    END { print n + 0 }' "$f")
  if [ "$has" -gt 0 ]; then echo "$d $blk"; else echo "NONE"; fi
done < "$list" > /tmp/groups.$$
total=$(wc -l < "$list")
none=$(grep -c '^NONE$' /tmp/groups.$$)
grep -v '^NONE$' /tmp/groups.$$ | sort | uniq -c | sort -rn > /tmp/groups.$$.c
keys=$(wc -l < /tmp/groups.$$.c)
shared=$(awk '$1 >= 2 { s += $1 } END { print s + 0 }' /tmp/groups.$$.c)
reuses=$(awk '$1 >= 2 { s += $1 - 1 } END { print s + 0 }' /tmp/groups.$$.c)
reuses2=$(awk '$1 >= 3 { s += $1 - 2 } END { print s + 0 }' /tmp/groups.$$.c)
echo "mode=$mode units=$total no_block=$none keys=$keys units_in_shared_keys=$shared reuses_if_admit_first=$reuses reuses_if_admit_second=$reuses2"
echo "group size histogram (size count):"; awk '{ print $1 }' /tmp/groups.$$.c | sort -n | uniq -c | sort -k2 -n | awk '{ printf " %s:%s", $2, $1 } END { print "" }'
echo "largest groups:"; head -12 /tmp/groups.$$.c
rm -f /tmp/groups.$$ /tmp/groups.$$.c
