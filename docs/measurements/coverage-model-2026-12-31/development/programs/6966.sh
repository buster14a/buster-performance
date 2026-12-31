# issue: 6966
# on: cc O2
# what: a unit with more than 65,536 floating constants is refused
. "$LIB"
awk 'BEGIN {
    printf "double a[]={"
    for (i = 0; i < 100000; i++) {
        if (i) printf ","
        printf "%d.5", i
    }
    print "};"
}' > a.c
LIMIT=30
compiles a.c
