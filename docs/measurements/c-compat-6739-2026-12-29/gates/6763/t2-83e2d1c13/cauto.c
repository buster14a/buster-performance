/* C23 inferred auto controls: build one BUSTER_CASE from 1 to 16. */

#if BUSTER_CASE == 1
/* String literal decay yields a char pointer. */
int main(void)
{
    auto text = "abc";
    int bad = _Generic(text, char *: 0, default: 1)
        || text[0] != 'a' || text[1] != 'b' || text[2] != 'c' || text[3] != '\0'
        || sizeof(text) != sizeof(char *);
    return bad ? 1 : 0;
}
#elif BUSTER_CASE == 2
/* Pointee qualifiers survive inference. */
int main(void)
{
    const volatile int origin = 9;
    auto p = &origin;
    int bad = _Generic(p, const volatile int *: 0, default: 1) || *p != 9;
    return bad ? 2 : 0;
}
#elif BUSTER_CASE == 3
/* Scalar lvalue conversion removes top-level const. */
int main(void)
{
    const int origin = 7;
    auto copy = origin;
    copy += 3;
    int bad = _Generic(copy, int: 0, default: 1) || copy != 10 || origin != 7;
    return bad ? 3 : 0;
}
#elif BUSTER_CASE == 4
/* Integer promotions widen unsigned char operands. */
int main(void)
{
    unsigned char byte = 200;
    auto promoted = byte + byte;
    int bad = _Generic(promoted, int: 0, default: 1) || promoted != 400;
    return bad ? 4 : 0;
}
#elif BUSTER_CASE == 5
/* Function designator decay yields a function pointer. */
static int twice(int value)
{
    return value * 2;
}

int main(void)
{
    auto fn = twice;
    int bad = _Generic(fn, int (*)(int): 0, default: 1) || fn(7) != 14;
    return bad ? 5 : 0;
}
#elif BUSTER_CASE == 6
/* Aggregate lvalue inference keeps a value copy. */
struct Pair
{
    int left;
    int right;
};

int main(void)
{
    struct Pair origin = {
        3,
        4,
    };
    auto copy = origin;
    copy.left = 9;
    int bad = _Generic(copy, struct Pair: 0, default: 1)
        || copy.left != 9 || copy.right != 4 || origin.left != 3 || origin.right != 4;
    return bad ? 6 : 0;
}
#elif BUSTER_CASE == 7
/* Enum lvalues retain their enumerated type. */
enum Color
{
    RED = 1,
    BLUE = 6
};

int main(void)
{
    enum Color seed = BLUE;
    auto color = seed;
    int bad = _Generic(color, enum Color: 0, default: 1)
        || color != BLUE || (int)color != 6;
    return bad ? 7 : 0;
}
#elif BUSTER_CASE == 8
/* The initializer is evaluated exactly once. */
static int advance(int *count)
{
    *count += 1;
    return *count * 10;
}

int main(void)
{
    int calls = 0;
    auto value = advance(&calls);
    int bad = _Generic(value, int: 0, default: 1) || calls != 1 || value != 10;
    return bad ? 8 : 0;
}
#elif BUSTER_CASE == 9
/* A for-init auto declaration types the loop counter. */
int main(void)
{
    int total = 0;
    int wrong_type = 0;
    for (auto i = 0; i < 4; ++i)
    {
        wrong_type += _Generic(i, int: 0, default: 1);
        total += i;
    }
    int bad = total != 6 || wrong_type != 0;
    return bad ? 9 : 0;
}
#elif BUSTER_CASE == 10
/* Address of an array keeps pointer-to-array type. */
int main(void)
{
    int numbers[3] = {
        2,
        4,
        6,
    };
    auto whole = &numbers;
    int bad = _Generic(whole, int (*)[3]: 0, default: 1)
        || sizeof(*whole) != sizeof(numbers) || (*whole)[2] != 6;
    return bad ? 10 : 0;
}
#elif BUSTER_CASE == 11
/* Usual arithmetic conversions produce unsigned int. */
int main(void)
{
    unsigned int mask = 5u;
    auto mixed = mask + 1;
    int bad = _Generic(mixed, unsigned int: 0, default: 1)
        || mixed != 6u || mixed - 7u != ~0u;
    return bad ? 11 : 0;
}
#elif BUSTER_CASE == 12
/* Wide integer literal keeps long long type. */
int main(void)
{
    auto wide = 5000000000LL;
    int bad = _Generic(wide, long long: 0, default: 1)
        || wide != 5000000000LL || sizeof(wide) != sizeof(long long);
    return bad ? 12 : 0;
}
#elif BUSTER_CASE == 13
/* Floating literal keeps float type. */
int main(void)
{
    auto ratio = 1.25f;
    int bad = _Generic(ratio, float: 0, default: 1)
        || ratio != 1.25 || sizeof(ratio) != sizeof(float);
    return bad ? 13 : 0;
}
#elif BUSTER_CASE == 14
/* Inference preserves a void pointer expression. */
int main(void)
{
    int target = 12;
    void *erased = &target;
    auto p = erased;
    int bad = _Generic(p, void *: 0, default: 1) || *(int *)p != 12;
    return bad ? 14 : 0;
}
#elif BUSTER_CASE == 15
/* Conditional expression converts to long long and picks one branch. */
int main(void)
{
    int hit = 0;
    int miss = 0;
    int flag = 1;
    auto result = flag ? (hit++, 7) : (miss++, 20000000000LL);
    int bad = _Generic(result, long long: 0, default: 1)
        || result != 7 || hit != 1 || miss != 0;
    return bad ? 15 : 0;
}
#elif BUSTER_CASE == 16
/* Relational expressions infer int, not _Bool. */
int main(void)
{
    int left = 3;
    int right = 7;
    auto less = left < right;
    int bad = _Generic(less, int: 0, default: 1)
        || less != 1 || sizeof(less) != sizeof(int);
    return bad ? 16 : 0;
}
#else
#error BUSTER_CASE must be 1..16
#endif
