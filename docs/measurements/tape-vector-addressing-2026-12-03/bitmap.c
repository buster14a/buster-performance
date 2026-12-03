#ifndef WIDTH
#define WIDTH 16
#endif
typedef unsigned long long Vec __attribute__((vector_size(WIDTH), aligned(1), may_alias));
void uncased_identifiers(unsigned char *out, const unsigned char *alpha, const unsigned char *ident,
                        const unsigned char *upper, const unsigned char *lower, unsigned bytes)
{
    for (unsigned i = 0; i < bytes; i += WIDTH) {
        Vec letters = *(const Vec *)(alpha+i) & *(const Vec *)(ident+i);
        Vec cased = *(const Vec *)(upper+i) | *(const Vec *)(lower+i);
        *(Vec *)(out+i) = letters & ~cased;
    }
}
