#!/bin/bash
# shapes8.sh: shapes of 2abda1111's kinds on head 0e8e27d2a (s1: global_symbol loads the kinds where it uses them;
# s2: the kinds table without a select; s3: both), built in build/wt-head into build/g2-4252/bin8/.
cd /home/user/buster/build/wt-head || exit 1
git checkout -q --detach 0e8e27d2a || exit 1
for v in s1 s2 s3; do
    git checkout -q -- src
    case $v in
        s1) python3 /home/user/buster/build/g2-4252/s1.py . ;;
        s2) python3 /home/user/buster/build/g2-4252/s2.py . ;;
        s3) python3 /home/user/buster/build/g2-4252/s1.py . && python3 /home/user/buster/build/g2-4252/s2.py . ;;
    esac
    git diff > /home/user/buster/build/g2-4252/bin8/$v.diff
    echo "$v: $(git diff --stat | tail -1)"
    if BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_PGO_TRAIN='' BUSTER_PGO_CORPUS='' \
       BUSTER_CLANG_TIMING=off BUSTER_PARALLEL_CODEGEN=auto BUSTER_RELEASE_PARTS=0 ./build.sh --config Release --jobs 3 > /home/user/buster/build/g2-4252/bin8/$v.log 2>&1; then
        cp --reflink=never build/compiler /home/user/buster/build/g2-4252/bin8/$v
        echo "built $v"
    else
        echo "FAILED $v"
    fi
done
git checkout -q -- src
echo done
