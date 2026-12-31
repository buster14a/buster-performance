# issue: 6296
# on: cc O2
# what: two empty case ranges are refused as duplicate case values
. "$LIB"
cat > a.c <<'E'
int f(int x) { switch (x) { case 5 ... 3: return 1; case 2 ... 1: return 2; default: return 0; } }
E
compiles a.c
