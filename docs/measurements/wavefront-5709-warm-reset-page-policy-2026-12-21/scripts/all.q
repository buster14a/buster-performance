./build.sh base
./build.sh head
./build.sh tools
./fixab.sh 0 basic 300
./pair.sh cold cc-base cc-head
./fixab.sh 1 basic 300
./pair.sh control cc-base cc-base2
./fixab.sh 2 basic 300
./fixab.sh 3 basic 300
./gate.sh build
./gate.sh self
./gate.sh tile
./gate.sh ctest
./gate.sh sqlite
./gate.sh lua
./gate.sh musl
./gate.sh rad
./gate.sh san
