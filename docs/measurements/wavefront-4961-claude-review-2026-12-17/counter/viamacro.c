#define F() __COUNTER__
int y0 = F();
#if F() == 1
int okf;
#endif
