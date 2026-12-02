int run(const unsigned char* op, int n, int* mem)
{
    int acc = 0;
    for (int i = 0; i < n; i++)
    {
        switch (op[i])
        {
        case 0: acc += mem[0]; break;
        case 1: acc -= mem[1]; break;
        case 2: acc ^= mem[2]; break;
        case 3: mem[3] = acc; break;
        case 4: acc *= 3; break;
        case 5: acc >>= 1; break;
        case 6: mem[acc & 7] = i; break;
        case 7: acc |= mem[4]; break;
        default: acc = 0; break;
        }
    }
    return acc;
}
