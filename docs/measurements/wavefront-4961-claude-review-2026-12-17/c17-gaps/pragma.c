#define P _Pragma("pack(push,1)")
P
struct s { char c; int i; };
_Pragma("pack(pop)")
int sz = sizeof(struct s);
