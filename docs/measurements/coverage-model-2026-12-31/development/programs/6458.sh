# issue: 6458
# on: cc O2
# what: a declarator after an initializer spanning tiles is refused (from 24,818 numbers on at these revisions; the report has 24,817)
. "$LIB"
LIMIT=30
awk 'BEGIN {
    n = 100000;
    printf "int a[%d] = { ", n;
    for (i = 0; i < n; i += 1) printf "%s%d", i ? ", " : "", i;
    print " }, b = 3;";
}' > a.c
compiles a.c
