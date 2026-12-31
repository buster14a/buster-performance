# issue: 6486
# on: cc
# what: an old-style function returning a function pointer survives a tile cut at its parameter declaration
. "$LIB"
awk 'BEGIN {
    for (i = 0; i < 16376; i++) print "int tentative;";
    print "static int g(int n) { return n; }";
    printf "int (*factory(k))(int) char k;%128s{ return k ? g : 0; }\n", "";
    print "int use(void) { return factory(1)(42); }";
}' > a.c
compiles a.c
