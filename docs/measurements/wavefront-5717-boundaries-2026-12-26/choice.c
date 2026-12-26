#define CAT(a,b) a##b
int a = CAT(__COUN, TER__);
int b = CAT(__COUN, TER__);
#if CAT(__COUN, TER__) == 2
#define CHOICE 1
#else
#define CHOICE 0
#endif
int c = CHOICE;
