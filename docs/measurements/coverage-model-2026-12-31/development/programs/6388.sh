# issue: 6388
# on: cc
# what: an empty initializer for a scalar inside a static aggregate is refused
. "$LIB"
cat > a.c <<'E'
int s[2] = { {}, 1 };
E
compiles a.c -std=gnu17
