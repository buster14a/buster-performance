#!/usr/bin/env bash
# End-to-end controls for the map and profile flags. Run under the 9700X lock.
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
cd "$root"
work=$root/fixture
mkdir -p "$work"
cd "$work"
compiler=$root/compiler/build/compiler
cat > unit.c <<'SRC'
volatile int seen;
__attribute__((noinline)) int decide(int n)
{
    switch (n)
    {
        case -4: seen += 3; return 20;
        case 0: seen += 5; return 18;
        case 7: seen += 7; return 16;
        default: seen += n; return 11;
    }
}
int main(void)
{
    return decide(-4) != 20 || decide(0) != 18 || decide(7) != 16 || decide(12) != 11 || seen != 27;
}
SRC
"$compiler" --tier1 --lanes 1 -c unit.c -o plain.o
"$compiler" --tier1 --lanes 1 --tier1-layout-map=decide -c unit.c -o map.o 2> map.txt
cmp plain.o map.o
read -r tag name signature blocks ranges < <(grep "^tier1-layout-map-v1 " map.txt)
[[ $tag == tier1-layout-map-v1 && $name == decide && $blocks -gt 3 ]]
{
    printf 'buster-tier1-layout-v1 1\n%s %s 1 %s' "$name" "$signature" "$blocks"
    for (( block=0; block<blocks; block++ )); do
        if (( block == blocks - 1 )); then printf ' 16'; else printf ' 0'; fi
    done
    printf '\n'
} > valid.profile
"$compiler" --tier1 --lanes 1 --tier1-layout-profile=valid.profile -c unit.c -o hot.o
if cmp -s plain.o hot.o; then
    echo 'The matching profile did not change the fixture object.' >&2
    exit 1
fi
for object in plain hot; do
    cc -o "$object" "$object.o"
    timeout 10 "./$object"
done
"$compiler" --tier1 --tier1-layout-profile=valid.profile -S unit.c -o hot.s
"$compiler" --tier1 --tier1-layout-profile=valid.profile unit.c -o direct
timeout 10 ./direct
sed '2s/ [0-9a-f]\{16\} / 0000000000000000 /' valid.profile > stale.profile
"$compiler" --tier1 --lanes 1 --tier1-layout-profile=stale.profile -c unit.c -o stale.o
cmp plain.o stale.o
{ printf 'buster-tier1-layout-v1 2\n'; tail -1 valid.profile; tail -1 valid.profile; } > duplicate.profile
sed '2s/$/ 18446744073709551616/' valid.profile > invalid.profile
for profile in missing duplicate invalid; do
    if "$compiler" --tier1 --tier1-layout-profile="$profile.profile" -c unit.c -o "$profile.o" > "$profile.log" 2>&1; then
        exit 1
    fi
    grep -Fq 'cannot read Tier 1 layout profile' "$profile.log"
    test ! -e "$profile.o"
done
echo 'Training map, matching and stale profiles, malformed inputs, and all code-generation modes passed.'
