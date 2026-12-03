unsigned long word_sum(const unsigned long *words, unsigned n)
{
    unsigned long value = 0;
    for (unsigned i = 0; i < n; ++i) value += words[i];
    return value;
}
