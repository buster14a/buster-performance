# issue: 7013
# on: cc
# what: goto past an array of pointers to a VLA compiles without a diagnostic
. "$LIB"
cat > jump.c <<'E'
int f(int n) {
    goto done;
    int (*rows[2])[n];
done:
    return 0;
}
E
diagnosed jump.c
