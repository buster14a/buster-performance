int classify(unsigned v)
{
    switch (v) {
#if CONTROL
    case '0': return 2;
    case '1': return 3;
    case '2': return 4;
    case '3': return 5;
    case '4': return 6;
    case '5': return 7;
    case '6': return 8;
    case '7': return 9;
    case '8': return 10;
    case '9': return 11;
    case 'a': return 12;
    case 'e': return 13;
    case 'i': return 14;
    case 'o': return 15;
    case 'u': return 16;
    case 'y': return 17;
#else
    case '0': case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9': return 2;
    case 'a': case 'e': case 'i': case 'o': case 'u': case 'y': return 3;
#endif
    case 0x1000: return 18;
    default: return 1;
    }
}
