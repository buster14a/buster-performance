# issue: 6303
# on: cc
# what: a missing -include header is silently ignored instead of diagnosed
. "$LIB"
cat > plain.c <<'E'
int a;
E
diagnosed plain.c -include nope.h
