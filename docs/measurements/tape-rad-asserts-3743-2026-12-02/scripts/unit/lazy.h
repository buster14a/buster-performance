#define SYS_ONE 1
#define SYS_ASSERT(e) ((e) ? (void) 0 : note (#e, __FILE__, __LINE__))
