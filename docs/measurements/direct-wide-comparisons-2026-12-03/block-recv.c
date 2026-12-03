typedef unsigned long L;
typedef unsigned __int128 U;
struct Block { U wide; L tail; };
U accept_block(L p0,L p1,L p2,L p3,L p4,L p5,L p6,struct Block block,U b,L last)
{
    return (block.wide^b) + ((U)block.tail<<64) + last;
}
U var_block(L p0,L p1,L p2,L p3,L p4,L p5,L p6,...)
{
    __builtin_va_list ap;
    __builtin_va_start(ap,p6);
    struct Block block = __builtin_va_arg(ap,struct Block);
    U b=__builtin_va_arg(ap,U);
    L last=__builtin_va_arg(ap,L);
    __builtin_va_end(ap);
    return (block.wide^b) + ((U)block.tail<<64) + last;
}
