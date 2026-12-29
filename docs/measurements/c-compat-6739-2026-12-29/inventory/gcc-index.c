// Read declaration facts from an unmodified GCC 16.2.0 source directory.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    const char* source;
    int line;
    const char* name;
    const char* type;
    const char* library_type;
    const char* alias;
    const char* non_iso;
    const char* fallback;
    const char* attributes;
    const char* implicit;
    const char* condition;
} Entry;

#define DEF_BUILTIN(id, name, kind, type, lib, both, fallback, ext, attr, implicit, cond) \
    { __FILE_NAME__, __LINE__, #name, #type, #lib, #both, #ext, #fallback, #attr, #implicit, #cond },
static const Entry entries[] =
{
#include <builtins.def>
};
#undef DEF_BUILTIN

typedef struct
{
    int line;
    const char* name;
    const char* signature;
    const char* mask;
    const char* mask2;
    const char* machine;
} X86;

#define BDESC(m, m2, code, name, id, cmp, flag) { __LINE__, name, #flag, #m, #m2, #code },
#define BDESC_FIRST(k1, k2, m, m2, code, name, id, cmp, flag) BDESC(m, m2, code, name, id, cmp, flag)
#define BDESC_END(first, last)
static const X86 targets[] =
{
#include <config/i386/i386-builtin.def>
};

static const char* flag(const char* expression)
{
    const char* label = expression;
    if (strstr(expression, "floatn_builtin_p"))
    {
        label = "target-floatn";
    }
    else if (strstr(expression, "flag_sanitize"))
    {
        label = "sanitizer-dependent";
    }
    else if (strstr(expression, "flag_tree_parallelize_loops"))
    {
        label = "parallelism-dependent";
    }
    else if (strstr(expression, "libc_has_function"))
    {
        label = "target-libc";
    }
    else if (strpbrk(expression, " ()"))
    {
        label = "conditional";
    }
    return label;
}

static void emit(const Entry* e, const char* name, int alias)
{
    printf("%s\t%s:%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",
        name, e->source, e->line, alias ? e->library_type : e->type, alias ? "library" : "direct",
        flag(e->alias), flag(e->non_iso), flag(e->fallback), flag(e->attributes), flag(e->implicit), flag(e->condition));
}

static void generic(void)
{
    puts("name\tsource\ttype\tform\tboth\tnon_ansi\tfallback\tattributes\timplicit\tcondition");
    for (size_t i = 0; i < sizeof(entries) / sizeof(*entries); ++i)
    {
        const Entry* e = &entries[i];
        if (e->name[0] != '"')
        {
            fprintf(stderr, "No literal name %s:%d %s\n", e->source, e->line, e->name);
            continue;
        }
        // The preprocessor leaves adjacent string literals in a stringified argument.
        char name[256];
        size_t used = 0;
        for (const char* p = e->name; *p; ++p)
        {
            if (*p != ' ' && *p != '"')
            {
                if (used == sizeof(name) - 1)
                {
                    abort();
                }
                name[used++] = *p;
            }
        }
        name[used] = 0;
        emit(e, name, 0);
        if (strcmp(e->alias, "false") && strncmp(name, "__builtin_", 10) == 0)
        {
            emit(e, name + 10, 1);
        }
    }
}

static void x86(void)
{
    puts("name\tsource\ttype_or_selector\tisa\tisa2\tmachine_pattern\ttrailing_spaces");
    for (size_t i = 0; i < sizeof(targets) / sizeof(*targets); ++i)
    {
        const X86* t = &targets[i];
        if (t->name)
        {
            const char* sig = t->signature;
            if (strncmp(sig, "(int)", 5) == 0)
            {
                sig += 5;
                sig += strspn(sig, " ");
            }
            const size_t size = strcspn(t->name, " ");
            if (size + strspn(t->name + size, " ") != strlen(t->name))
            {
                abort();
            }
            printf("%.*s\ti386-builtin.def:%d\t%s\t%s\t%s\t%s\t%zu\n",
                (int)size, t->name, t->line, sig, t->mask, t->mask2, t->machine, strlen(t->name) - size);
        }
    }
}

int main(int argc, char** argv)
{
    int status = 0;
    if (argc == 2 && !strcmp(argv[1], "generic"))
    {
        generic();
    }
    else if (argc == 2 && !strcmp(argv[1], "x86"))
    {
        x86();
    }
    else
    {
        status = 2;
    }
    return status || fflush(stdout) || ferror(stdout);
}
