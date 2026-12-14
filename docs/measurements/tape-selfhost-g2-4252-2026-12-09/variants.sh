#!/bin/bash
# variants.sh: head and each variant (and all of them) as znver5 Release compilers in build/g2-4252/bin/.
cd /home/user/buster || exit 1
mkdir -p build/g2-4252/bin
until grep -q "^base " build/zen5-base.log; do sleep 10; done
cp --reflink=never build/main-wt/build/compiler build/g2-4252/bin/base
build() {
    build/selfhost-4252/zen5-build.sh . > build/g2-4252/bin/$1.log 2>&1 && cp --reflink=never build/compiler build/g2-4252/bin/$1 && echo "built $1" || echo "FAILED $1"
}
git checkout -q src
build head
for p in build/g2-4252/variants/v*.patch; do
    name=$(basename $p .patch)
    git apply $p && build $name
    git checkout -q src
done
git apply build/g2-4252/variants/v*.patch && build all
git checkout -q src
echo done
