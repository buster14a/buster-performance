int printf(const char *, ...);
int main(void)
{
    const char *s = "aéz"; /* a Latin-1 byte: not UTF-8 */
    printf("%d %d %d\n", (unsigned char)s[1], (int)sizeof("ÿ€"), 'é');
    return 0;
}
