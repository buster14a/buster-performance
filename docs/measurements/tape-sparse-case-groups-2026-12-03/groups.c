int group32(int v)
{
    switch (v) {
    case 510: return 4;
    case -8: case -7: case -6: case -5: case -4: return 5;
    case 0: case 1: case 7: case 13: case 45: case 63: return 6;
    case -1000: return 7;
    default: return 8;
    }
}
int group64(unsigned long v)
{
    switch (v) {
    case 5: return 10;
    case 0x8000000000000000ul: case 0x8000000000000001ul: case 0x800000000000003ful:
    case 0x800000000000001ful: case 0x800000000000000bul: case 0x8000000000000009ul: return 11;
    case 0xfffffffffffffffcul: case 0xfffffffffffffffbul: case 0xfffffffffffffff9ul: case 0xfffffffffffffff8ul:
    case 0xfffffffffffffff7ul: case 0xfffffffffffffffcul-2: return 12;
    case 0x7ffffffffffffffdul: case 0x7ffffffffffffffeul: case 0x7ffffffffffffffful: return 13;
    }
    return 14;
}
int boundaries(unsigned v)
{
    int result=0;
    switch (v) {
    case 0x7ffffffeu: case 0x7fffffffu: case 0x80000000u: result=15; break;
    case 0xfffffffdu: case 0xfffffffeu: case 0xffffffffu: result=16; break;
    case 1000: case 1064: case 1128: case 1192: case 1256: case 1320: result=17; break;
    case 4: result=18; /* fall through */
    case 5: case 6: case 7: result+=v; break;
    }
    return result;
}
int nested(int v, int w)
{
    switch (v) {
    case -30: case -29: case -28:
        switch (w) { case 10: case 11: case 12: return 2; case 300: return 4; default: return 7; }
    case 10000: return 1;
    default: return 6;
    }
}
