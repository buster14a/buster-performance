// Equality-only local inference, included after window.c. This works over
// the function's name slots, never over the occurrences in one window.
// Each known terminal and each deferred operation links to itself. Caller
// checks the terminal's separate "known" flag before accepting a type.

static Bytes select_four(Bytes a, Bytes b, Bytes c, Bytes d, Bytes index)
{
    Bytes first = _mm512_permutex2var_epi8(a, index, b);
    Bytes second = _mm512_permutex2var_epi8(c, index, d);
    return _mm512_mask_blend_epi8(_mm512_movepi8_mask(index), first, second);
}

// The dictionary builder guarantees 1..256 slots, in-range links and
// self-links for padding. All pages of one round read the previous round.
void jump_locals(uint8_t *links, unsigned size)
{
    Bytes a = _mm512_loadu_si512(links);
    if (size <= 64)
    {
        for (unsigned i = 0; i < 6; ++i)
        {
            a = at(a, a);
        }
    }
    else
    {
        Bytes b = _mm512_loadu_si512(links + 64);
        if (size <= 128)
        {
            for (unsigned i = 0; i < 7; ++i)
            {
                Bytes x = _mm512_permutex2var_epi8(a, a, b);
                b = _mm512_permutex2var_epi8(a, b, b);
                a = x;
            }
        }
        else
        {
            Bytes c = _mm512_loadu_si512(links + 128);
            Bytes d = _mm512_loadu_si512(links + 192);
            for (unsigned i = 0; i < 8; ++i)
            {
                Bytes x = select_four(a, b, c, d, a);
                Bytes y = select_four(a, b, c, d, b);
                Bytes z = select_four(a, b, c, d, c);
                d = select_four(a, b, c, d, d);
                a = x;
                b = y;
                c = z;
            }
            _mm512_storeu_si512(links + 128, c);
            _mm512_storeu_si512(links + 192, d);
        }
        _mm512_storeu_si512(links + 64, b);
    }
    _mm512_storeu_si512(links, a);
}
