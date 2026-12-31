# issue: 6809
# on: cc O2
# what: a labelled pragma pack pop that skips another frame restores the wrong packing and mislays out a struct
. "$LIB"
cat > a.c <<'E'
int printf(const char *, ...);
#pragma pack(push, outer, 1)
#pragma pack(push, inner, 2)
#pragma pack(pop, outer)
struct S { char c; int i; };
int main(void) { printf("%zu\n", sizeof(struct S)); return 0; }
E
same a.c
