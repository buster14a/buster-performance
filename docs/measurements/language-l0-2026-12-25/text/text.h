// Input stays readable until the last use of the name table. Files may end
// exactly at a guard page. Token columns have 64 private slots of slack.
#ifndef L0_TEXT_H
#define L0_TEXT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define T_WORDS(X)                                                                                                                                             \
    X(CODE,code) X(TYPE,type) X(DATA,data) X(IMPORT,import) X(FN,fn) X(PURE,pure) X(EXPORT,export) X(PUBLIC,public) \
    X(STRUCT,struct) X(ENUM,enum) X(DISTINCT,distinct) X(MUT,mut) X(ZERO,zero) X(UNDEFINED,undefined) \
    X(TRUE,true) X(FALSE,false) X(IF,if) X(ELSE,else) X(AND,and) X(OR,or) X(FOR,for) X(BY,by) X(LOOP,loop) \
    X(SWITCH,switch) X(BREAK,break) X(CONTINUE,continue) X(RETURN,return) X(FOREACH,foreach) X(IN,in) X(WHEN,when) \
    X(VECTOR,vector) X(MASK,mask) X(U8,u8) X(S8,s8) X(U16,u16) X(S16,s16) X(U32,u32) X(S32,s32) X(U64,u64) X(S64,s64) \
    X(F32,f32) X(F64,f64) X(BOOL,bool)
#define T_SYMBOLS(X)                                                                                                                                           \
    X(OPEN, "(")                                                                                                                                               \
    X(CLOSE, ")") X(LEFT, "[") X(RIGHT, "]") X(BEGIN, "{") X(END, "}") X(COMMA, ",") X(SEMI, ";") X(COLON, ":") X(DOT, ".") X(AT, "@") X(INV, "~") X(NOT, "!") \
        X(LT, "<") X(GT, ">") X(ASSIGN, "=") X(ADD, "+") X(SUB, "-") X(MUL, "*") X(DIV, "/") X(MOD, "%") X(BAND, "&") X(BOR, "|") X(XOR, "^") X(SHL, "<<")     \
            X(SHR, ">>") X(NE, "!=") X(LE, "<=") X(GE, ">=") X(EQ, "==") X(ADDE, "+=") X(SUBE, "-=") X(MULE, "*=") X(DIVE, "/=") X(MODE, "%=") X(BANDE, "&=")  \
                X(BORE, "|=") X(XORE, "^=") X(SHLE, "<<=") X(SHRE, ">>=") X(RANGE, "..") X(ARROW, "=>")

enum TKind
{
    T_EOF,
    T_NAME,
    T_NUM,
    T_CHAR,
    T_STRING,
    T_REAL,
#define T_ENUM(A, B) T_##A,
    T_SYMBOLS(T_ENUM) T_WORDS(T_ENUM)
#undef T_ENUM
        T_LIMIT,
    T_LF,
    T_BLANK,
    T_BAD
};
enum TError
{
    TX_OK,
    TX_BYTE,
    TX_NAME,
    TX_SEMI,
    TX_CHAR,
    TX_STRING,
    TX_ESCAPE,
    TX_NUMBER,
    TX_OVERFLOW,
    TX_SPACE
};

enum { T_HOT = 16384 };
typedef struct TEntry TEntry;
struct TEntry
{
    const uint8_t* spelling;
    uint64_t value;
    uint32_t length;
    uint8_t kind;
};
typedef struct TNames TNames;
struct TNames
{
    TEntry* entry;
    uint32_t count;
    uint32_t capacity;
    uint32_t* slots;
    void* keys;
    uint32_t mask;
};
typedef struct Tokens Tokens;
struct Tokens
{
    uint8_t* kind;
    uint32_t* off;
    uint32_t* id;
    uint32_t count;
    uint32_t capacity;
    uint32_t fault;
    int error;
};
extern const char* const t_label[T_LIMIT];
extern const char* const t_error[];
bool t_prepare(Tokens* t, uint32_t length);
void t_free(Tokens* t);
bool t_init(TNames* names);
void t_release(TNames* names);
bool t_scan(TNames* names, Tokens* t, const uint8_t* input, uint32_t length);
// Linked only by the differential test.
bool plain_init(TNames* names);
bool plain_scan(TNames* names, Tokens* t, const uint8_t* input, uint32_t length);
#endif
