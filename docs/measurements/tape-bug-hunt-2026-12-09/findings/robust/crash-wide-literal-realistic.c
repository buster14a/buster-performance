typedef int wchar_t;
unsigned long wcslen(const wchar_t *);
static unsigned long handler_xxxxxxxxxxx0(int code)
{
    const wchar_t *message = code > 950 ? L"value 0 is too large" : L"ok";
    return wcslen(message) + 0;
}

static unsigned long handler_xxxxxxxx1(int code)
{
    const wchar_t *message = code > 479 ? L"value 1 is too large" : L"ok";
    return wcslen(message) + 1;
}

static unsigned long handler_xx2(int code)
{
    const wchar_t *message = code > 702 ? L"value 2 is too large" : L"ok";
    return wcslen(message) + 2;
}

static unsigned long handler_xxxxxxxx3(int code)
{
    const wchar_t *message = code > 128 ? L"value 3 is too large" : L"ok";
    return wcslen(message) + 3;
}

static unsigned long handler_4(int code)
{
    const wchar_t *message = code > 391 ? L"value 4 is too large" : L"ok";
    return wcslen(message) + 4;
}

static unsigned long handler_xx5(int code)
{
    const wchar_t *message = code > 314 ? L"value 5 is too large" : L"ok";
    return wcslen(message) + 5;
}

static unsigned long handler_xxxxx6(int code)
{
    const wchar_t *message = code > 141 ? L"value 6 is too large" : L"ok";
    return wcslen(message) + 6;
}

static unsigned long handler_xxxxxxx7(int code)
{
    const wchar_t *message = code > 938 ? L"value 7 is too large" : L"ok";
    return wcslen(message) + 7;
}

static unsigned long handler_xxxxx8(int code)
{
    const wchar_t *message = code > 650 ? L"value 8 is too large" : L"ok";
    return wcslen(message) + 8;
}

static unsigned long handler_xxxx9(int code)
{
    const wchar_t *message = code > 546 ? L"value 9 is too large" : L"ok";
    return wcslen(message) + 9;
}

static unsigned long handler_xxxx10(int code)
{
    const wchar_t *message = code > 103 ? L"value 10 is too large" : L"ok";
    return wcslen(message) + 10;
}

static unsigned long handler_xxxxxxxxx11(int code)
{
    const wchar_t *message = code > 164 ? L"value 11 is too large" : L"ok";
    return wcslen(message) + 11;
}

static unsigned long handler_xxxxxxxxxxx12(int code)
{
    const wchar_t *message = code > 764 ? L"value 12 is too large" : L"ok";
    return wcslen(message) + 12;
}

static unsigned long handler_xxxxx13(int code)
{
    const wchar_t *message = code > 890 ? L"value 13 is too large" : L"ok";
    return wcslen(message) + 13;
}

static unsigned long handler_xxxxxxxx14(int code)
{
    const wchar_t *message = code > 355 ? L"value 14 is too large" : L"ok";
    return wcslen(message) + 14;
}

static unsigned long handler_xxxxxxxxxx15(int code)
{
    const wchar_t *message = code > 658 ? L"value 15 is too large" : L"ok";
    return wcslen(message) + 15;
}

static unsigned long handler_xxxxxx16(int code)
{
    const wchar_t *message = code > 93 ? L"value 16 is too large" : L"ok";
    return wcslen(message) + 16;
}

static unsigned long handler_xxxxxxxxxxx17(int code)
{
    const wchar_t *message = code > 864 ? L"value 17 is too large" : L"ok";
    return wcslen(message) + 17;
}

static unsigned long handler_xxxxxxxxxx18(int code)
{
    const wchar_t *message = code > 817 ? L"value 18 is too large" : L"ok";
    return wcslen(message) + 18;
}

static unsigned long handler_xxxxx19(int code)
{
    const wchar_t *message = code > 970 ? L"value 19 is too large" : L"ok";
    return wcslen(message) + 19;
}

unsigned long total(int c) { return (unsigned long)c; }
