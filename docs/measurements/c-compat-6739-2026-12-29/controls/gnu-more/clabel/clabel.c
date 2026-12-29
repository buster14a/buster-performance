// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// GNU17 __label__ conformance controls, one per -DBUSTER_CASE=1..16.

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to 1..16"
#elif BUSTER_CASE == 1
int main(void)
{
    __label__ done;
    int rc = 0;
    goto done;
    rc = 1;
done:
    return rc;
}
#elif BUSTER_CASE == 2
int main(void)
{
    __label__ again;
    int n = 3;
again: if (--n > 0)
    {
        goto again;
    }
    return n;
}
#elif BUSTER_CASE == 3
int main(void)
{
    __label__ hop, done;
    int rc = 2;
    goto hop;
    goto done;
hop: rc = 0;
done: return rc;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int rc = 1;
    {
        __label__ inside;
        goto inside;
        rc = 2;
    inside: return rc - 1;
    }
}
#elif BUSTER_CASE == 5
int main(void)
{
    int rc = 0;
    { __label__ step; goto step; rc = 10; step: rc += 1; }
    { __label__ step; goto step; rc = 20; step: rc += 2; }
    return rc == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    __label__ x;
    int rc = 1;
    { __label__ x; goto x; rc = 2; x: rc = rc == 1 ? 0 : rc; }
    goto x;
    rc = 3;
x:
    return rc;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int rc = 1;
    { __label__ x; goto x; rc = 2; x: rc = rc == 1 ? 0 : rc; }
    goto x;
    rc = 3;
x:
    return rc;
}
#elif BUSTER_CASE == 8
int main(void)
{
    __label__ out;
    int rc = 1;
    { goto out; rc = 2; }
    rc = 3;
out:
    return rc == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 9
#define STEP(v, dst) \
    do { __label__ done; dst = (v); if (dst == 0) goto done; dst += 7; done: ; } while (0)
int main(void)
{
    int a = 9;
    int b = 9;
    STEP(0, a);
    STEP(1, b);
    return a != 0 || b != 8;
}
#elif BUSTER_CASE == 10
#define HOP(bit, jump) do { __label__ done; if (jump) goto done; state |= (bit); done: ; } while (0)
int main(void)
{
    __label__ done;
    int state = 0;
    HOP(1, 1); HOP(2, 0);
    goto done;
    state = 4;
done: return state != 2;
}
#elif BUSTER_CASE == 11
int main(void)
{
    __label__ main;
    int rc = 1;
    goto main;
    rc = 2;
main:
    return rc == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    __label__ rc;
    int rc = 1;
    goto rc;
    rc = 2;
rc:
    return rc == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int rc = 0;
    for (int i = 0; i < 4; i += 1)
    {
        __label__ again; goto again; rc += 10; again: rc += 1;
    }
    return rc != 4;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int rc = 0;
    goto x; rc = 9;
x: rc += 1; if (rc == 1)
    {
        __label__ x; goto x; rc = 5; x: rc += 2;
    }
    return rc != 3;
}
#elif BUSTER_CASE == 15
int main(void)
{
    __label__ outer;
    int rc = 1;
    { __label__ inner; goto inner; rc = 3; inner: rc = rc == 1 ? 0 : rc; goto outer; }
    rc = 2;
outer:
    return rc;
}
#elif BUSTER_CASE == 16
int main(void)
{
    __label__ out;
    int rc = 1;
    { { goto out; } rc = 2; }
    rc = 3;
out:
    return rc == 1 ? 0 : 1;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
