#pragma pack(1)
struct A { char c; int i; };
#pragma pack(pop)
struct B { char c; int i; };
int packed(void) { return (int)(10*sizeof(struct A)+sizeof(struct B)); }
