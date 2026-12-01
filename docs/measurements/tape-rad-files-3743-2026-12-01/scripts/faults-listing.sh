#!/usr/bin/env bash
# Faults planted in the search directories' lists and in __has_include (the final form), one at a time: each is built
# and `test-tape` run, which must fail. Usage: faults.sh [BUSTER_CHECKOUT]   (clean checkout; each fault taken out again)
set -u
cd "${1:-.}"
if [ -n "$(git status --short)" ]; then echo "the checkout has changes: commit them first"; exit 1; fi
log=$(mktemp -d)
run() {
    name=$1; file=$2; old=$3; new=$4
    python3 - "$file" "$old" "$new" <<'PY'
import sys
p, old, new = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(p).read()
assert s.count(old) == 1, (p, old, s.count(old))
open(p, 'w').write(s.replace(old, new))
PY
    if ./build.sh --config Release > "$log/build.log" 2>&1; then
        if timeout 300 ./build/compiler test-tape > "$log/test.log" 2>&1; then echo "MISSED  $name"; else echo "caught  $name: $(grep -m1 'test-tape:' "$log/test.log" | cut -c1-150)"; fi
    else
        echo "nobuild $name"
    fi
    git checkout -q -- "$file"
}
F=src/buster/compiler/c_tape_front.c
run "a list asked for a name's whole path, not its first component" $F "    while (component < length && name[component] != '/')" "    while (component < length)"
run "a name's component hashed by its first byte" $F "                component = hashed ? component : front_component_hash(name, length);" "                component = hashed ? component : front_component_hash(name, 1u);"
run "a directory whose turned name is found, trusted" $F "exact = names[at] == 0 && fstatat(fd, (const char*)turned, &found, AT_SYMLINK_NOFOLLOW) != 0;" "exact = names[at] != 0 || fstatat(fd, (const char*)turned, &found, AT_SYMLINK_NOFOLLOW) != 0;"
run "a list of twice as many names" $F "#define BUSTER_FRONT_LISTED_NAMES 4096u " "#define BUSTER_FRONT_LISTED_NAMES 8192u "
run "no directory too large by its size" $F "        (uint64_t)size.st_size <= BUSTER_FRONT_LISTED_BYTES)" "        (uint64_t)size.st_size <= UINT64_MAX)"
run "a directory listed at its first miss" $F "#define BUSTER_FRONT_LISTING_MISSES 2u " "#define BUSTER_FRONT_LISTING_MISSES 1u "
run "a directory never listed" $F "        if (F->directory_misses[directory] >= BUSTER_FRONT_LISTING_MISSES)" "        if (F->directory_misses[directory] >= 200u)"
run "a name the list has, taken for one it lacks" $F "        lacks = names[at] == 0;" "        lacks = names[at] != 0;"
run "a name with a byte past ASCII asked of the lists" $F "    return component != 0 && !dots && bits < 0x80u ? front_include_hash(name, component, 0) : 0u;" "    return component != 0 && !dots && bits < 0x100u ? front_include_hash(name, component, 0) : 0u;"
run "a name of dots asked of the lists" $F "    const bool dots = name[0] == '.' && (component == 1 || (component == 2 && name[1] == '.'));" "    const bool dots = false;"
run "a record's length read a byte late" $F "memcpy(&record, records + at + 16, 2);" "memcpy(&record, records + at + 17, 2);"
run "a name read from the byte before it" $F "const uint8_t* const name = records + at + 19;" "const uint8_t* const name = records + at + 18;"
run "a listed directory never asked" $F "            if (!lacks && directory_length + 1u + length < BUSTER_FRONT_NAME_BYTES)" "            if (!lacks && F->directory_listed[d] != BUSTER_FRONT_LISTING_NAMES && directory_length + 1u + length < BUSTER_FRONT_NAME_BYTES)"
run "a directory taken for a file by __has_include" $F "exists = fstat(fd, &status) == 0 && S_ISREG(status.st_mode);" "exists = fstat(fd, &status) == 0 && !S_ISLNK(status.st_mode);"
run "a file __has_include found, lost to the include after it" $F "        exists = fstat(fd, &status) == 0 && S_ISREG(status.st_mode);
        (void)close(fd);" "        exists = fstat(fd, &status) == 0 && S_ISREG(status.st_mode);
        (void)close(fd);
        F->infos[found].loaded = 1;"
run "the set half as large as its names" $F "        while (capacity < count * 2u)" "        while (capacity < count / 2u)"
./build.sh --config Release > "$log/build.log" 2>&1
./build/compiler test-tape | tail -2 | cut -c1-120
git status --short
