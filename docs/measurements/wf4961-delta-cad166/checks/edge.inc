static void generate_edge(FILE* f, unsigned index)
{
    static const char* const forms[] = {
        "->a", "<<=", ">>=", ">>==", "<<==", "<::>", "<:", ":>",
        "+++","-->", "--=", "===", "&&", "||", "^^", "~", "!",
        "%=", "!=","<=",">=","*=","+=", "-=", "&=", "|=", "^=",
        "==", "&&=", "--", "++", "<<<=", ">>>>", "->", "##",
        "<?", "<%", "%>", "/=", "/*x*/+", "(x)", "+0x1.ep+2+", "++ +",
        "<<", ">>", "><", ">><", "!=", ":>>=", "<::", "\\\n+", "<:0:>", ""
    };
    const unsigned mode = index % 8u;
    const unsigned length[] = { 1u, 2u, 8u, 23u, 24u, 25u, 63u, 64u, 65u, 127u, 128u, 191u, 192u, 193u, 254u, 255u, 256u, 257u, 512u };
    const unsigned n = length[r(sizeof(length) / sizeof(length[0]))];
    char word[520];
    word[0] = 'a';
    for (unsigned j = 1u; j < n; j++)
    {
        word[j] = "aB$_49"[r(6u)];
    }
    word[n] = 0;
    for (unsigned j = 0u; j < ((index / 8u) % 64u); j++)
    {
        fputc(' ', f);
    }
    if (mode == 0u || mode == 1u)
    {
        fprintf(f, "int %s;int run(void){return ++%s + --%s + (%s>>=1);}\n", word, word, word, word);
    }
    else if (mode == 2u)
    {
        fprintf(f, "int %s<:3:> = <%%0, 1, 2%%>; int run(int x){return %s<:x:>-- + ++x;}\n", word, word);
    }
    else
    {
        fputs("int run(int x) { int y = 4; x", f);
        const unsigned k = 1u + r(5u);
        for (unsigned j = 0; j < k; j++)
        {
            fputs(forms[r(sizeof(forms) / sizeof(forms[0]))], f);
            if (mode == 7u)
            {
                fputc((int)r(256u), f);
            }
            if (mode == 6u)
            {
                fputs(word, f);
            }
        }
        fputs("y; return x+y; }\n", f);
    }
}
