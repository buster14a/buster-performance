#!/bin/bash
# hello.sh NAME ROUNDS COMPILER...: a static hello against libc.a through link-foreign --time, default path and --scalar.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-2924 EXCLUSIVE_TITLE='link-foreign twins' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2924
name=$1; rounds=$2; shift 2
mkdir -p $name
printf '#include <stdio.h>\nint main(void) { printf("hello %%d\\n", 42); return 0; }\n' > $name/hello.c
gcc -O2 -c -o $name/hello.o $name/hello.c || exit 1
f() { gcc -print-file-name=$1; }
echo "-static -o /tmp/claude-fable-hello $(f crt1.o) $(f crti.o) $(f crtbeginT.o) $name/hello.o --start-group $(f libgcc.a) $(f libgcc_eh.a) $(f libc.a) --end-group $(f crtend.o) $(f crtn.o)" > $name/args.txt
cat > $name/turn.sh <<TURN
#!/bin/bash
for c in $*; do
    for path in vector scalar; do
        flag=; [ \$path = scalar ] && flag=--scalar
        for i in 1 2 3 4 5 6 7 8 9 10 11; do
            taskset -c 2-9 ./compiler-\$c link-foreign \$flag --lanes 1 --time \$(cat $name/args.txt) >> $name/\$c-\$path.txt 2>&1
        done
    done
done
TURN
chmod +x $name/turn.sh
for round in $(seq 1 $rounds); do
    ~/buster-fast-bench/exclusive.sh ./$name/turn.sh
done
/tmp/claude-fable-hello > $name/run.txt 2>&1
echo done > $name/done
