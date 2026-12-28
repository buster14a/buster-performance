struct Rec
{
    uint64_t caller, v, external, direct;
    uint32_t p, d, next, cc, depth, child;
    uint32_t calls, branches, stores, loads;
    uint8_t kinds[64];
};
