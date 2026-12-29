#if BUSTER_CASE == 1
int f(void) { return (int)sizeof(void); }
#elif BUSTER_CASE == 2
int f(void) { return (int)sizeof(void*); }
#elif BUSTER_CASE == 3
void sample(void);
int f(void) { return (int)sizeof sample(); }
#elif BUSTER_CASE == 4
int f(void) { return (int)sizeof((void)1); }
#elif BUSTER_CASE == 5
int f(void) { return __extension__ (int)sizeof(void); }
#elif BUSTER_CASE == 6
#define S sizeof(void)
int f(void) { return (int)S; }
#elif BUSTER_CASE == 7
#include <sysprobe.h>
int f(void) { return (int)SYSTEM_SIZE; }
#elif BUSTER_CASE == 8
#include <sysprobe.h>
int f(void) { return (int)SYSTEM_ID(sizeof(void)); }
#elif BUSTER_CASE == 9
int f(void) { return (int)(sizeof(void) + sizeof(void)); }
#elif BUSTER_CASE == 10
enum { size = sizeof(void) };
int f(void) { return size; }
#elif BUSTER_CASE == 11
int f(void) { return (int)(sizeof(sizeof(void))); }
#elif BUSTER_CASE == 12
int f(void) { return 1 ? 2 : (int)sizeof(void); }
#elif BUSTER_CASE == 13
int f(void) { return (int)(__extension__ 1 + sizeof(void)); }
#elif BUSTER_CASE == 14
int f(void) { return _Generic(0, int: 1, default: (int)sizeof(void)); }
#elif BUSTER_CASE == 15
static inline int inner(void) { return (int)sizeof(void); }
int f(void) { return inner() + inner(); }
#elif BUSTER_CASE == 16
__extension__ static inline int inner(void) { return (int)sizeof(void); }
int f(void) { return inner(); }
#else
#error "define BUSTER_CASE as 1..16"
#endif
