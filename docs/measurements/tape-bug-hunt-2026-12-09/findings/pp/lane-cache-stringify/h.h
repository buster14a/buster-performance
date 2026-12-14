#define STR(x) #x
#define XSTR(x) STR(x)
static inline const char *cfg(void) { return XSTR(CFG); }
