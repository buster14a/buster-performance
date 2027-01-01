#define STAY STAY
int STAY = 9;
#define NAME x
#define REPEAT(x) ((x) + (x))
#define NAME_OF_CALL REPEAT
#define FWD(f) f
int NAME = FWD(NAME_OF_CALL)(4);
#undef NAME
int NAME = 6;
