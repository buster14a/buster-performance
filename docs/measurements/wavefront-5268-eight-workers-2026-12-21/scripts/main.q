./cold.sh 0 basic
./warm.sh 0 basic 300
./cold.sh 0 lat
./warm.sh 0 lat 300
./cold.sh 0 mem
./warm.sh 0 mem 300
./cold.sh 1 basic
./warm.sh 1 basic 300
./empty.sh 0
./kprof.sh c.thp.w8
./kprof.sh c.nothp.w8
./kprof.sh m.thp.w8
./kprof.sh c.thp.w1
./kprof.sh c.nothp.w1
./kprof.sh m.thp.w1
./cold.sh 2 basic
./warm.sh 2 basic 300
./cold.sh 0 td
./warm.sh 0 td 300
./cold.sh 1 lat
./cold.sh 1 mem
./cold.sh 3 basic
./empty.sh 1
./ceiling.sh read
./ceiling.sh write
