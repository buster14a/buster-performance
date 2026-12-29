#ifndef SAVED_HEADER
#define SAVED_HEADER
enum { one_byte = sizeof(void) };
static inline unsigned get_count(void)
{
    return (unsigned)sizeof(void);
}
#endif
