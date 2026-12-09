#!/bin/bash
# variants2.sh: the fixes' commit (fix), with v1's reshape (v1), and the two bit_cast shapes over v1 (s1, s2), as znver5
# Release compilers in build/g2-4252/bin2/.
cd /home/user/buster || exit 1
mkdir -p build/g2-4252/bin2
cp --reflink=never build/g2-4252/bin/base build/g2-4252/bin2/base
build() {
    build/selfhost-4252/zen5-build.sh . > build/g2-4252/bin2/$1.log 2>&1 && cp --reflink=never build/compiler build/g2-4252/bin2/$1 && echo "built $1" || echo "FAILED $1"
}
git checkout -q src
build fix
git apply build/g2-4252/variants/v1-wide.patch && build v1
git checkout -q src
git apply build/g2-4252/s1.patch && build s1
git checkout -q src
git apply build/g2-4252/s2.patch && build s2
git checkout -q src
echo done
