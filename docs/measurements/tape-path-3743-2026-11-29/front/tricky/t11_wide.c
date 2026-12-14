#define S(x) #x
#define L 1
#define u 2
#define U 3
#define u8 4
wchar_t *w = L"hello\n\x41\101é" L"é€𝄞" L"";
char16_t *a = u"a€€𝄞\xffff";
char32_t *b = U"z\U0001d11e𝄞\xffffffff";
char *c = u8"éé" "€\U0001d11e";
int d = L'a' + L'\x7fffffff' + L'é' + L'€' + L'\0' + L'\n';
unsigned e = U'a' + U'𝄞' + U'\U0001d11e';
const char *f = S(L"x") S(u"y") S(U'z') S(u8"w") S(L'q');
L + u + U + u8;
