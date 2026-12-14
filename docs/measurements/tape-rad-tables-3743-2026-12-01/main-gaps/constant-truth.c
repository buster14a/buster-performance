static _Bool b = 1 ? 300 : 3;
static _Bool c = 1 << 13;
long run(long v)
{
    return v + b + c;
}
