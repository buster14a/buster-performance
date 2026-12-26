static unsigned random_word(void)
{
    static unsigned state = 0x6ffa34d1u;
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}
enum { LEN = 8*64 };
static _Alignas(64) uint8_t k[LEN], db[LEN], dp[LEN];
static uint64_t runs, tokens;
static void check(Carry c, unsigned n)
{
    Carry start = c;
    walk(&c, k, n, db, dp);
    for (unsigned i=0; i<n; ++i)
    {
        start.carry_brace += (k[i]==18) - (k[i]==19);
        start.carry_paren += (k[i]==16) - (k[i]==17);
        if (db[i] != start.carry_brace || dp[i] != start.carry_paren)
        {
            fprintf(stderr, "mismatch at %llu/%u: %u,%u vs %u,%u\n", (unsigned long long)runs, i,
                    db[i], dp[i], start.carry_brace, start.carry_paren);
            exit(1);
        }
    }
    if (c.carry_brace!=start.carry_brace || c.carry_paren!=start.carry_paren)
    {
        fprintf(stderr, "wrong final carry\n");
        exit(1);
    }
    runs++;
    tokens += n;
}
int main(void)
{
    for (unsigned c=0; c<65536; ++c)
    {
        Carry start = { (uint8_t)c, (uint8_t)(c>>8) };
        check(start, 0);
        for (unsigned kind=15; kind<=19; ++kind)
        {
            memset(k, kind, LEN);
            check(start, LEN);
        }
    }
    // Every string of eight symbols over {other, (, ), {, }} in all eight lanes.
    for (unsigned w=0; w<390625u; ++w)
    {
        unsigned n=w;
        for (unsigned j=0; j<8; ++j)
        {
            k[j] = 15u + n%5u;
            n /= 5u;
        }
        for (unsigned j=1; j<8; ++j)
            memcpy(k+j*8, k, 8);
        check((Carry){(uint8_t)w, (uint8_t)(w>>8)}, 64);
    }
    // Unrelated lanes and arbitrary bytes, including values folded by lookup instructions.
    for (unsigned w=0; w<65536u; ++w)
    {
        for (unsigned i=0; i<LEN; ++i)
        {
            unsigned r=random_word();
            k[i] = (uint8_t)((w&1u) ? 15u+r%5u : r);
        }
        check((Carry){(uint8_t)w, (uint8_t)(w>>8)}, LEN);
    }
    printf("%llu calls, %llu tokens, both depth arrays and final carries match\n",
           (unsigned long long)runs, (unsigned long long)tokens);
    return 0;
}
