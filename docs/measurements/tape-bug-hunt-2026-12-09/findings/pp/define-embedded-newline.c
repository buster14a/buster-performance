/* compile with:  -D'Y=1
#define Z 2'       (a -D whose value holds a newline; see define-embedded-newline.sh) */
int printf(const char *, ...);
#define STR(x) #x
#define XSTR(x) STR(x)
int main(void)
{
    printf("%s %s\n", XSTR(Y), XSTR(Z));
    return 0;
}
