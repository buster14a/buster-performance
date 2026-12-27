// Wire format between the independent interpreter and a sanitized instance
// of one module. Only cases on which the reference terminated normally
// reach native evaluation. Memory follows this header.
typedef struct Native Native;
struct Native
{
    char name[64];
    unsigned seed;
    unsigned size;
    unsigned long long args[8];
    unsigned length[8];
    unsigned long long result;
    unsigned long long hash;
};
