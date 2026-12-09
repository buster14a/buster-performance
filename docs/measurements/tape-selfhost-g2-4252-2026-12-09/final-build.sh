#!/bin/bash
# final-build.sh: znver5 Release compilers of the merged head (this tree) and of the main it merged (build/main-wt),
# into build/g2-4252/bin3/.
cd /home/user/buster || exit 1
mkdir -p build/g2-4252/bin3
build/selfhost-4252/zen5-build.sh build/main-wt > build/g2-4252/bin3/base.log 2>&1 && cp --reflink=never build/main-wt/build/compiler build/g2-4252/bin3/base && echo "built base $(git -C build/main-wt rev-parse --short HEAD)" || echo "FAILED base"
build/selfhost-4252/zen5-build.sh . > build/g2-4252/bin3/head.log 2>&1 && cp --reflink=never build/compiler build/g2-4252/bin3/head && echo "built head $(git rev-parse --short HEAD)" || echo "FAILED head"
echo done
