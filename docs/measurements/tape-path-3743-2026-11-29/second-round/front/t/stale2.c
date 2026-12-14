#pragma push_macro("K")
#define K 1
#define RESTORE _Pragma("pop_macro(\"K\")")
#define SAVE _Pragma("push_macro(\"K\")")
int a = K;
SAVE
#undef K
#define K 2
int b = K;
RESTORE
int c = K;
SAVE
#undef K
#define K 3
int d = K;
RESTORE
int e = K;
int tail_2;
