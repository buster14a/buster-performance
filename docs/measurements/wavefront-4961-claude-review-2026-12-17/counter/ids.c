enum { BASE = __COUNTER__ };
#define ID (__COUNTER__ - BASE - 1)
int id0 = ID;
int id1 = ID;
int id2 = ID;
