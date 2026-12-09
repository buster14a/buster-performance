#!/bin/bash
# shapes10.sh: shapes of operand_ident_lparen's cold branch on 95d0cb1a3 (h1: one call for the three scans; h3: next
# loaded after the branch; h4: both), znver5 Release compilers into build/g2-4252/bin10/.
cd /home/user/buster/build/wt-head || exit 1
for v in h1 h3 h4; do
    git checkout -q -- src; git checkout -q --detach 95d0cb1a3 || exit 1
    case $v in
        h1) python3 /home/user/buster/build/g2-4252/h1.py . ;;
        h3) python3 /home/user/buster/build/g2-4252/h3.py . ;;
        h4) python3 /home/user/buster/build/g2-4252/h1.py . && python3 /home/user/buster/build/g2-4252/h3.py . ;;
    esac
    git diff > /home/user/buster/build/g2-4252/bin10/$v.diff
    if BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_PGO_TRAIN='' BUSTER_PGO_CORPUS='' \
       BUSTER_CLANG_TIMING=off BUSTER_PARALLEL_CODEGEN=auto BUSTER_RELEASE_PARTS=0 ./build.sh --config Release --jobs 3 > /home/user/buster/build/g2-4252/bin10/$v.log 2>&1; then
        cp --reflink=never build/compiler /home/user/buster/build/g2-4252/bin10/$v; echo "built $v"
    else
        echo "FAILED $v"; grep -m3 error /home/user/buster/build/g2-4252/bin10/$v.log
    fi
done
git checkout -q -- src
echo done
