#define END }
#define INC __COUNTER__
static int first(void) { return INC; }
int after[1+INC];
static int second(void) { return VALUE; END
#undef VALUE
#define VALUE 99
int g(void) { return second(); }
