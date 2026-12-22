typedef unsigned long U64;
typedef struct String8 { unsigned char* str; U64 size; } String8;
__attribute__((noinline)) static U64 read_at(String8 string, U64 off) { return off < string.size ? string.str[off] : 0; }
int printf(const char*, ...);
int main(void)
{
    static unsigned char text[4096];
    for (int i = 0; i < 4096; i += 1) { text[i] = (unsigned char)(i * 7); }
    String8 s = { text, sizeof(text) };
    U64 sum = 0;
    for (U64 i = 0; i < 200000000; i += 1) { sum += read_at(s, i & 4095); }
    printf("%lu\n", sum);
    return 0;
}
