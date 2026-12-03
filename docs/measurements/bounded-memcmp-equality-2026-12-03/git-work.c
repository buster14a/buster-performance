#include "git-compat-util.h"
#include "hash.h"

int git_oid_probe(const struct object_id *a, const struct object_id *b)
{
#if GIT_ORDER
    return oidcmp(a, b);
#else
    return oideq(a, b);
#endif
}
