#ifdef unix
#define V "unix is defined"
#else
#define V "unix is not defined"
#endif
static inline const char *os(void) { return V; }
