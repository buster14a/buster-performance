#!/bin/bash
# one.sh CC N LINE
cd /tmp/claude-0/s/373547657006/scratchpad/m; n=$2; t=$(basename $1).$n
{ cat ../pre.h; echo "$3"; } > $t.c
grep -q ' f(' <<<"$3" && m='int main(void){return f(3);}' && [[ $3 == *"int f(void)"* ]] && m='int main(void){return f();}'
[[ -z $m && $3 =~ (int|long|double)\ r ]] && m='int main(void){return (int)r;}'
[[ $3 == *'int r[]'* && $3 != *' f('* ]] && m='int main(void){return r[2]+sizeof r;}'
[[ $3 == *'*r ='* ]] && m='int main(void){return *r;}'
echo "${m:-int main(void)\{return 0;\}}" | tr -d '\\' >> $t.c
if timeout 20 $1 -w -c $t.c -o $t.o 2>$t.e; then
  echo 'int fn(int a){return a;} const char*f2(const char**a){return 0;}' > $t.x.c
  clang -w $t.o $t.x.c -no-pie -o $t.b 2>$t.l && { timeout 5 ./$t.b; echo "ok $?"; } || echo "LINKFAIL $(head -c80 $t.l)"
else echo "refused"; fi > $t.r
