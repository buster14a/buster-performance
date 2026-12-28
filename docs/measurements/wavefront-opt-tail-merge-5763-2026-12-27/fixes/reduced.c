short g, *p = &g;
#define X ++*p,
#define X4 X X X X
#define X16 X4 X4 X4 X4
#define X64 X16 X16 X16 X16
#define X256 X64 X64 X64 X64
int main(void) { return X256 X256 X256 X256 *p; }
