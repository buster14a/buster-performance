/* Record real GCC option stanzas and the keys used to decode them, without copying help text. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int metadata(const char* x)
{
    static const char* const names[] = {
        "Language", "TargetVariable", "Variable", "TargetSave", "Enum", "EnumValue", "HeaderInclude", "SourceInclude",
    };
    int match = 0;
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        match |= strcmp(x, names[i]) == 0;
    }
    return match;
}

static int flag(const char* line, const char* what)
{
    const char* p = line;
    size_t n = strlen(what);
    int hit = 0;
    while (!hit && (p = strstr(p, what)) != NULL)
    {
        hit = (p == line || p[-1] == ' ') && (p[n] == ' ' || p[n] == '\0');
        p += n;
    }
    return hit;
}

static void field(const char* line, const char* key)
{
    const char* begin = strstr(line, key);
    if (begin)
    {
        begin += strlen(key);
        size_t n = strcspn(begin, ")");
        fwrite(begin, 1, n, stdout);
    }
    else
    {
        putchar('-');
    }
}

static int options(const char* file)
{
    FILE* fp = fopen(file, "r");
    int ok = fp != NULL;
    if (ok)
    {
        char* buf = NULL;
        size_t cap = 0;
        unsigned l = 0;
        unsigned first = 0;
        unsigned row = 0;
        char* name = NULL;
        while (getline(&buf, &cap, fp) >= 0)
        {
            ++l;
            buf[strcspn(buf, "\r\n")] = 0;
            if (*buf != ';')
            {
                if (!*buf)
                {
                    if (row == 1 && name && !metadata(name))
                    {
                        fprintf(stderr, "%s:%u missing flags\n", file, first);
                        ok = 0;
                    }
                    row = 0;
                }
                else if (++row == 1)
                {
                    free(name);
                    name = strdup(buf);
                    first = l;
                    if (!name)
                    {
                        ok = 0;
                        break;
                    }
                }
                else if (row == 2 && !metadata(name))
                {
                    for (char* p = buf; *p; ++p)
                    {
                        if (*p == '\t')
                        {
                            *p = ' ';
                        }
                    }
                    const char* scope = strstr(file, "c.opt") ? (flag(buf, "C") ? "C" : "other-language") :
                                        strstr(file, "i386.opt") ? "x86" : "shared";
                    const char* kind = flag(buf, "JoinedOrMissing") ? "joined-or-missing" :
                                       flag(buf, "Joined") ? (flag(buf, "Separate") ? "either" : "joined") :
                                       flag(buf, "Separate") ? "separate" : "flag";
                    printf("%s\t%u\t-%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t", file, first, name, scope, kind,
                           flag(buf, "Warning"), flag(buf, "Optimization"), flag(buf, "Undocumented"),
                           flag(buf, "RejectNegative"), flag(buf, "Disabled"));
                    field(buf, "Alias(");
                    putchar('\t');
                    field(buf, "Enum(");
                    putchar('\t');
                    field(buf, "Negative(");
                    putchar('\n');
                }
            }
        }
        ok = ok && feof(fp) && !ferror(fp);
        free(name);
        free(buf);
        if (fclose(fp))
        {
            ok = 0;
        }
    }
    return ok;
}

int main(int argc, char** argv)
{
    int ok = argc > 1;
    puts("file\tline\toption\tscope\targument\twarning\toptimization\tundocumented\treject_negative\tdisabled_flag\talias\tenum\tnegative");
    for (int i = 1; ok && i < argc; ++i)
    {
        ok = options(argv[i]);
    }
    return ok && !fflush(stdout) && !ferror(stdout) ? 0 : 1;
}
