# issue: 6707
# on: cc
# what: an empty include directory is skipped when resolving <../x.h>, taking a later directory's header
. "$LIB"
mkdir -p a/inc b/inc
echo 'enum { WHICH = 1 };' > a/x.h
echo 'enum { WHICH = 2 };' > b/x.h
{
    printf 'int printf(const char *, ...);\n'
    i=1
    while [ $i -le 8 ]; do
        echo "extern int h$i;" > "b/inc/h$i.h"
        printf '#include <h%d.h>\n' "$i"
        i=$((i + 1))
    done
} > t.c
cat >> t.c <<'E'
#include <../x.h>
int which = WHICH;
int main(void) { printf("%d\n", which); return 0; }
E
same t.c -- -Ia/inc -Ib/inc
