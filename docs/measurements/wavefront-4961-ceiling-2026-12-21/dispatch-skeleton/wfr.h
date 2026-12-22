// Reader of buster-wf's --record traces ("WFR1"): function-body tokens after preprocessing, parameters, final file-scope
// symbols, structs and fields. Shared by the census and the standalone kernels of the #4961 ceiling research.
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

enum
{
    T_EOF = 0,
    T_IDENT = 1,
    T_INT = 2,
    T_STR = 3,
    T_CHAR = 4,
    T_INT64 = 5,
    T_FLOAT = 6,
    T_SPELL = 7,
    T_LP = 16,
    T_RP = 17,
    T_LB = 18,
    T_RB = 19,
    T_LK = 20,
    T_RK = 21,
    T_SEMI = 22,
    T_COMMA = 23,
    T_COLON = 24,
    T_QUEST = 25,
    T_DOT = 26,
    T_ARROW = 27,
    T_TILDE = 28,
    T_ASG = 32,
    T_SHRA = 42,
    T_LOR = 43,
    T_LAND = 44,
    T_BOR = 45,
    T_BXOR = 46,
    T_AMP = 47,
    T_EQ = 48,
    T_NE = 49,
    T_LT = 50,
    T_LE = 51,
    T_GT = 52,
    T_GE = 53,
    T_SHL = 54,
    T_SHR = 55,
    T_PLUS = 56,
    T_MINUS = 57,
    T_STAR = 58,
    T_SLASH = 59,
    T_PCT = 60,
    T_NOT = 61,
    T_DEC = 62,
    T_INC = 63,
    K_FLOAT128 = 64,
    K_VOID = 65,
    K_CHAR = 66,
    K_SHORT = 67,
    K_INT = 68,
    K_LONG = 69,
    K_UNSIGNED = 70,
    K_SIGNED = 71,
    K_STRUCT = 72,
    K_UNION = 73,
    K_ENUM = 74,
    K_TYPEDEF = 75,
    K_STATIC = 76,
    K_EXTERN = 77,
    K_CONST = 78,
    K_VOLATILE = 79,
    K_INLINE = 80,
    K_RESTRICT = 81,
    K_RETURN = 82,
    K_IF = 83,
    K_ELSE = 84,
    K_WHILE = 85,
    K_FOR = 86,
    K_DO = 87,
    K_BREAK = 88,
    K_CONTINUE = 89,
    K_SWITCH = 90,
    K_CASE = 91,
    K_DEFAULT = 92,
    K_SIZEOF = 93,
    K_GOTO = 94,
    K_BOOL = 95,
    K_FLOAT = 96,
    K_DOUBLE = 97,
    K_AUTO = 98,
    K_REGISTER = 99,
    K_ALIGNOF = 100,
    K_GENERIC = 101,
    K_SASSERT = 102,
    K_ATTR = 103,
    K_EXT = 104,
    K_ASM = 105,
    K_INT128 = 106,
    K_COMPLEX = 107,
    K_NORETURN = 108,
    K_TLS = 109,
    K_ALIGNAS = 110,
    K_TYPEOF = 111,
    K_VA_START = 112,
    K_VA_ARG = 113,
    K_VA_END = 114,
    K_VA_COPY = 115,
    K_OFFSETOF = 116,
    K_BUILTIN_LAST = 146,
};

enum
{
    SYM_NONE = 0,
    SYM_LOCAL_REG = 1,
    SYM_LOCAL_STACK = 2,
    SYM_GLOBAL = 3,
    SYM_RODATA = 4,
    SYM_BSS = 5,
    SYM_FUNC = 6,
    SYM_TYPEDEF = 7,
    SYM_ENUM = 8,
    SYM_TLS = 9,
};

#define REC_MAX_PARAMS 64u

typedef struct RecHeader
{
    uint32_t magic, version, n_units, n_funcs, n_syms, n_structs, n_fields, n_toks, n_events, n_i64s, n_f64s, n_idents;
} RecHeader;

typedef struct RecSym
{
    uint32_t unit_id, ident_id, ty, aux;
    int64_t val;
    uint8_t kind, flags;
    uint16_t pad;
} RecSym;

typedef struct RecStruct
{
    uint32_t unit_id, sid, size, align, first_field, field_count;
    uint8_t is_union, is_vector;
    uint16_t pad;
} RecStruct;

typedef struct RecField
{
    uint32_t ident_id, byte_off, ty;
    uint8_t bf_pos, bf_width;
    uint16_t pad;
} RecField;

typedef struct RecTok
{
    uint8_t kind, tok_len, bdepth, pdepth;
    uint32_t data;
} RecTok;

typedef struct RecEvent
{
    uint8_t b[8];
    uint32_t tok_rel, aux;
} RecEvent;

typedef struct RecFunc
{
    uint32_t unit_id, fn_id, ret_ty, tok_start, tok_count, ev_start, ev_count, mop_count, frame_size, i64_base, f64_base;
    uint16_t nparams, nlocals;
    uint32_t flags;
    uint32_t p[]; // param_ids[MAX], param_tys[MAX]
} RecFunc;

typedef struct Rec
{
    const RecHeader* h;
    const uint8_t* funcs;
    size_t func_stride;
    uint32_t max_params;
    const RecSym* syms;
    const RecStruct* structs;
    const RecField* fields;
    const RecTok* toks;
    const int64_t* i64s;
    const double* f64s;
} Rec;

static inline const RecFunc* rec_func(const Rec* r, uint32_t i)
{
    return (const RecFunc*)(const void*)(r->funcs + (size_t)i * r->func_stride);
}

static Rec rec_load(const char* path)
{
    Rec r = {0};
    const int fd = open(path, O_RDONLY);
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0)
    {
        fprintf(stderr, "cannot open %s\n", path);
        exit(2);
    }
    const uint8_t* const m = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, fd, 0);
    close(fd);
    r.h = (const RecHeader*)(const void*)m;
    const RecHeader* const h = r.h;
    const size_t rest = (size_t)h->n_syms * sizeof(RecSym) + (size_t)h->n_structs * sizeof(RecStruct) +
                        (size_t)h->n_fields * sizeof(RecField) + (size_t)h->n_toks * sizeof(RecTok) +
                        (size_t)h->n_events * sizeof(RecEvent) + (size_t)h->n_i64s * 8u + (size_t)h->n_f64s * 8u;
    const size_t fbytes = (size_t)st.st_size - sizeof(RecHeader) - rest;
    if (h->magic != 0x31524657u || h->n_funcs == 0u || fbytes % h->n_funcs != 0u)
    {
        fprintf(stderr, "bad trace %s\n", path);
        exit(2);
    }
    r.func_stride = fbytes / h->n_funcs;
    r.max_params = (uint32_t)((r.func_stride - sizeof(RecFunc)) / 8u);
    const uint8_t* p = m + sizeof(RecHeader);
    r.funcs = p;
    p += fbytes;
    r.syms = (const RecSym*)(const void*)p;
    p += (size_t)h->n_syms * sizeof(RecSym);
    r.structs = (const RecStruct*)(const void*)p;
    p += (size_t)h->n_structs * sizeof(RecStruct);
    r.fields = (const RecField*)(const void*)p;
    p += (size_t)h->n_fields * sizeof(RecField);
    r.toks = (const RecTok*)(const void*)p;
    p += (size_t)h->n_toks * sizeof(RecTok);
    p += (size_t)h->n_events * sizeof(RecEvent);
    r.i64s = (const int64_t*)(const void*)p;
    p += (size_t)h->n_i64s * 8u;
    r.f64s = (const double*)(const void*)p;
    return r;
}
