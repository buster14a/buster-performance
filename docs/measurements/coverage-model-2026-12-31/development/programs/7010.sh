# issue: 7010
# on: cc O2
# what: a static pointer that gets a string literal through a const pointer compares unequal to it
. "$LIB"
cat > a.c <<'E'
#include <stdio.h>
int main(void)
{
    const char* const text = "text";
    static const char* kept = text;
    printf("%d\n", kept == text);
    return 0;
}
E
# Older versions refuse the initializer, which is another fault.
limited $T -c a.c -o a.o > log 2>&1 || unsure "refused, which isn't this defect: $(head -1 log)"
same a.c
