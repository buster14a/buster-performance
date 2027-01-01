#define CAT_(a,b) a ## b
#define CAT(a,b) CAT_(a, b)
#define A 27
#define ID(x) x
#define EMPTY
int CAT(value_, A) = CAT(1,2);
int CAT_(,empty_lhs) = ID(EMPTY 10);
int CAT_(empty_rhs,) = CAT_(0x,1F);
unsigned CAT_(word,s) = CAT_(31,U);
