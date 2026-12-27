// Keep operands as independent runtime arguments, including in compound
// assignments. The caller and interpreter each read the same input bits.
#include <stdio.h>
int main(void)
{
    const char* types[] = {"u8", "s8", "u16", "s16", "u32", "s32", "u64", "s64", "f32", "f64"};
    const char* ops[] = {"==", "!=", "<", ">", "<=", ">=", "+", "-", "*", "/", "%", "<<", ">>", "&", "|", "^"};
    for (unsigned i = 0; i < 10; ++i)
    {
        const char* t = types[i];
        unsigned count = i < 8 ? 16 : 10;
        for (unsigned j = 0; j < count; ++j)
        {
            printf("code op_%s_%u : fn (x: %s, y: %s) %s {\n    return x %s y;\n}\n", t, j, t, t, j < 6 ? "bool" : t, ops[j]);
            if (j >= 6)
            {
                printf("code set_%s_%u : fn (x: %s, y: %s) %s {\n    data z = x;\n    z %s= y;\n    return z;\n}\n", t, j, t, t, t, ops[j]);
            }
        }
        printf("code neg_%s : fn (x: %s) %s {\n    return -x;\n}\n", t, t, t);
        printf("code half_%s : fn (x: %s, y: %s) %s {\n    return (x + y) / 2;\n}\n", t, t, t, t);
        if (i < 8)
        {
            printf("code inv_%s : fn (x: %s) %s {\n    return ~x;\n}\n", t, t, t);
            printf("code inner_%s : fn (x: %s, y: %s) %s {\n    return (x * y) / (y - x);\n}\n", t, t, t, t);
            printf("code byneg_%s : fn (x: %s) %s {\n    return x / -1;\n}\n", t, t, t);
        }
    }
    return ferror(stdout) != 0;
}
