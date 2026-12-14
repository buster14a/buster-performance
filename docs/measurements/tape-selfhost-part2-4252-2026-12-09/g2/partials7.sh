#!/bin/bash
# partials7.sh: partial reverts of 2abda1111 (attribute kinds) on head 0e8e27d2a, built in build/wt-head as znver5
# Release compilers into build/g2-4252/bin7/, to find which part costs sqlite3.c's plain -c +0.1 M instructions:u.
cd /home/user/buster/build/wt-head || exit 1
git checkout -q --detach 0e8e27d2a || exit 1
for p in p1 p2 p3; do
    git checkout -q -- src
    case $p in
        p1) sed -i '/^                        attributes->kinds |= tape_attribute_kind(action);$/d' src/buster/compiler/c_tape_types.c ;;
        p2) sed -i 's|cc->sym_kinds = (uint32_t\*)tape_arena_span(arena, (uint64_t)BUSTER_TAPE_SYMS_MAX \* 4u);|cc->sym_kinds = (uint32_t*)tape_arena_span(arena, (uint64_t)65536u * 4u);|' src/buster/compiler/c_tape_cc.c ;;
        p3) sed -i '/^    if (__builtin_expect(kinds != 0, 0))$/,/^    }$/d' src/buster/compiler/c_tape_cc.c ;;
    esac
    echo "$p: $(git diff --stat | tail -1)"
    git diff | grep -E '^[-+][^-+]' | head -6
    if BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_PGO_TRAIN='' BUSTER_PGO_CORPUS='' \
       BUSTER_CLANG_TIMING=off BUSTER_PARALLEL_CODEGEN=auto BUSTER_RELEASE_PARTS=0 ./build.sh --config Release --jobs 3 > /home/user/buster/build/g2-4252/bin7/$p.log 2>&1; then
        cp --reflink=never build/compiler /home/user/buster/build/g2-4252/bin7/$p
        echo "built $p"
    else
        echo "FAILED $p"
    fi
done
git checkout -q -- src
echo done
