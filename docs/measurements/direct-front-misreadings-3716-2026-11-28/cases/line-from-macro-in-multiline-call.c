#define F(a, b) a + b
#define BKPT g(__LINE__)
int g(int);
int h(void) { return F(BKPT,
 1); }
int k(void) { return F(__LINE__,
 1); }
