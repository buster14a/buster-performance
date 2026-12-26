#define X 1
#pragma push_macro("X")
#undef X
#define X 2
#define CAT(a,b) a##b
#define RESTORE CAT(_Pra,gma)("pop_macro(\"X\")")
int a = X; RESTORE int b = X;
#if X == 1
int c = 1;
#else
int c = 2;
#endif
