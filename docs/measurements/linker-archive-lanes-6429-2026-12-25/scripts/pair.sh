#!/bin/bash
# Five short holds: the small links with many rounds, by the builds of main and of -lanes; then the eight release links (#6429)
cd ~/buster-fast-bench/6363-claude/lanes || exit 1
export EXCLUSIVE_OWNER=claude-6429 EXCLUSIVE_TITLE="Linker: lanes for links from archives (#6429)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6429
here=$PWD; suite=$(realpath ../suite); mkdir -p /dev/shm/lanes-6429; clang -O2 pair.c -o pair -lm || exit 1
cd there; echo 'int main(void) { return 0; }' > cxx.cpp && clang++ -O2 -c cxx.cpp
printf '#include <iostream>\nint main(void)\n{\n    std::cout << "hello\\n";\n    return 0;\n}\n' > hellocxx.cpp && clang++ -O2 -c hellocxx.cpp
line() { "$@" -### 2>&1 | tail -1 | sed 's/"//g; s/^ *[^ ]* //; s/ -o a.out / /'; }
{ grep -E '^(hello|hello-static|sparse-(99|247|497|971|1964)k) ' cases
  echo "hello-c++ $PWD $(line clang++ hellocxx.o)"; echo "hello-c++-static $PWD $(line clang++ -static hellocxx.o)"; echo "hello-libstdc++.a $PWD $(line clang++ -static-libstdc++ -static-libgcc hellocxx.o)"; } > small
for l in clang godot firefox pytorch; do echo "$l $suite/$l-release @rsp"; done > first
for l in blender libmergedlo.so; do echo "$l $suite/$l-release @rsp"; done > second
for l in clickhouse tensorflow; do echo "$l $suite/$l-release @rsp" > $l; done
cd ..; : > pair.txt
~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./pair 250 /dev/shm/lanes-6429/out $here/ld-base $here/ld-lanes there/small >> pair.txt 2>&1; sleep 20
~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./pair 9 /dev/shm/lanes-6429/out $here/ld-int-base $here/ld-int-head there/first >> pair.txt 2>&1; sleep 20
~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./pair 15 /dev/shm/lanes-6429/out $here/ld-int-base $here/ld-int-head there/second >> pair.txt 2>&1; sleep 20
~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./pair 4 /dev/shm/lanes-6429/out $here/ld-int-base $here/ld-int-head there/clickhouse >> pair.txt 2>&1; sleep 20
~/buster-fast-bench/exclusive.sh timeout -k 5 110 ./pair 2 /dev/shm/lanes-6429/out $here/ld-int-base $here/ld-int-head there/tensorflow >> pair.txt 2>&1
rm -f /dev/shm/lanes-6429/out; rmdir /dev/shm/lanes-6429
echo finished >> pair.txt
