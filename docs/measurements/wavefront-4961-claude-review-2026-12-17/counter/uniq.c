#define CAT2(a,b) a##b
#define CAT(a,b) CAT2(a,b)
int CAT(v_, __COUNTER__) = 10;
int CAT(v_, __COUNTER__) = 11;
