export EXCLUSIVE_OWNER=haiku-4378 EXCLUSIVE_TITLE="tape tag scope 4378 timing" EXCLUSIVE_LINK="buster14a/buster#4378"
D="$HOME/buster-fast-bench/4378-claude"
E="$HOME/buster-fast-bench/exclusive.sh"
cd "$D"
for n in 5000 20000 80000; do
  python3 -c "import sys; n=int(sys.argv[1]); print(''.join(f'struct S{i} {{ int a; }};\n' for i in range(n)) + 'int f(void)\n{\n    int r = 0;\n' + ''.join(f'    struct S{i} {{ long b; }};\n    r += sizeof(struct S{i});\n' for i in range(n)) + '    return r;\n}')" $n > tags-$n.c
done
for rep in 1 2 3; do
for v in before after; do
  for n in 5000 20000 80000; do
    "$E" sh -c "cd $D/$v && perf stat -x, -e cycles:u -o $D/perf-$v-$n-$rep.txt ./build/compiler -c -w $D/tags-$n.c -o $D/tags-$v-$n.o; echo rc=\$?"
    echo "$v n=$n rep=$rep: $(grep cycles $D/perf-$v-$n-$rep.txt 2>/dev/null)"
  done
done
done
echo MEASURE_DONE
