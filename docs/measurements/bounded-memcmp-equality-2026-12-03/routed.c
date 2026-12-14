#ifdef RENAMED
extern int memcmp(const void *, const void *, unsigned long) __asm__("observed_cmp");
#else
extern int memcmp(const void *, const void *, unsigned long);
#endif
int check_route(const void *a,const void *b) {return !memcmp(a,b,17);}
