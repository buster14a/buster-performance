enum { a = __COUNTER__ };
#if __COUNTER__ == 1
int selected;
#endif
int b = __COUNTER__;
int c = a;
