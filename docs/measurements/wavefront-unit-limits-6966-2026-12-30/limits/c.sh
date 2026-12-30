U=$1; C="$2"; T=$(mktemp -d); clang -w -c $U.c -o $T/c.o & $C -w -c $U.c -o $T/b.o 2>$T/e || echo "$U REFUSED $(head -1 $T/e|cut -c1-100)"; wait
[ -f $T/b.o ] && { h(){ python3 /tmp/lm/dat.py $1; }; [ "$(h $T/c.o)" = "$(h $T/b.o)" ] && echo "$U same" || echo "$U DIFF"; }; rm -rf $T
