#define DO_PRAGMA(x) _Pragma(#x)
DO_PRAGMA(pack(push,1))
struct s { char c; int i; };
DO_PRAGMA(pack(pop))
int sz = sizeof(struct s);
