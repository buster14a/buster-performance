typedef unsigned long L;
typedef unsigned __int128 U;
struct Block { U wide; L tail; };
U accept_block(L,L,L,L,L,L,L,struct Block,U,L);
U var_block(L,L,L,L,L,L,L,...);
unsigned block_run(U a, U b, L n)
{
    struct Block block;
    block.wide=a; block.tail=n;
    U expected=(a^b) + ((U)n<<64) + n+3;
    return (accept_block(1,2,3,4,5,6,7,block,b,n+3)!=expected) |
           ((var_block(1,2,3,4,5,6,7,block,b,n+3)!=expected)<<1);
}
