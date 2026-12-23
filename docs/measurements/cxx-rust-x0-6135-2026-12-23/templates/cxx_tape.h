// buster#6135: the C++ tape that x0-cxx writes (X0_TAPE=file) and the prototypes read: one kind byte and one 32-bit
// datum a token. A name's datum is its number; a bracket's is its partner's place; an integer's its
// value's low 31 bits, with the top bit set for one that needs 64.
#ifndef X0_CXX_TAPE_H
#define X0_CXX_TAPE_H
#include <stdint.h>

// The engine's kinds up to 63 (c_wavefront_base.h), then what C++ adds.
enum
{
    K_EOF = 0, K_IDENT = 1, K_LIT_INT = 2, K_LIT_STR = 3, K_LIT_CHAR = 4, K_LIT_FLOAT = 6,
    K_LPAREN = 16, K_RPAREN = 17, K_LBRACE = 18, K_RBRACE = 19, K_LBRACKET = 20, K_RBRACKET = 21, K_SEMI = 22, K_COMMA = 23,
    K_COLON = 24, K_QUESTION = 25, K_DOT = 26, K_ARROW = 27, K_BITNOT = 28,
    K_ASSIGN = 32, K_ADD_ASSIGN, K_SUB_ASSIGN, K_MUL_ASSIGN, K_DIV_ASSIGN, K_MOD_ASSIGN, K_AND_ASSIGN, K_OR_ASSIGN, K_XOR_ASSIGN, K_SHL_ASSIGN,
    K_SHR_ASSIGN, K_LOR, K_LAND, K_BITOR, K_BITXOR, K_AMP, K_EQ, K_NE, K_LT, K_LE, K_GT, K_GE, K_SHL, K_SHR, K_PLUS, K_MINUS, K_STAR, K_SLASH,
    K_PERCENT, K_LNOT, K_DEC, K_INC,
    K_SCOPE = 64, K_ELLIPSIS, K_ARROWSTAR, K_DOTSTAR, K_SPACESHIP,
    K_KW = 72,
};

// Keywords, with the kind that each spelling gives.
#define X0_KEYWORDS(X) \
    X(VOID, "void") X(BOOL, "bool") X(CHAR, "char") X(CHAR8, "char8_t") X(CHAR16, "char16_t") X(CHAR32, "char32_t") X(WCHAR, "wchar_t") \
    X(SHORT, "short") X(INT, "int") X(LONG, "long") X(SIGNED, "signed") X(UNSIGNED, "unsigned") X(FLOAT, "float") X(DOUBLE, "double") \
    X(INT128, "__int128") X(FLOAT128, "__float128") X(FLOAT16, "_Float16") X(AUTO, "auto") X(DECLTYPE, "decltype") X(TYPENAME, "typename") \
    X(CLASS, "class") X(STRUCT, "struct") X(UNION, "union") X(ENUM, "enum") X(CONST, "const") X(VOLATILE, "volatile") X(RESTRICT, "__restrict") \
    X(TYPEDEF, "typedef") X(STATIC, "static") X(EXTERN, "extern") X(INLINE, "inline") X(VIRTUAL, "virtual") X(EXPLICIT, "explicit") \
    X(FRIEND, "friend") X(CONSTEXPR, "constexpr") X(CONSTEVAL, "consteval") X(CONSTINIT, "constinit") X(MUTABLE, "mutable") \
    X(THREAD_LOCAL, "thread_local") X(REGISTER, "register") X(EXTENSION, "__extension__") X(ATTRIBUTE, "__attribute__") X(ALIGNAS, "alignas") \
    X(NAMESPACE, "namespace") X(USING, "using") X(TEMPLATE, "template") X(CONCEPT, "concept") X(REQUIRES, "requires") X(OPERATOR, "operator") \
    X(PUBLIC, "public") X(PRIVATE, "private") X(PROTECTED, "protected") X(STATIC_ASSERT, "static_assert") X(ASM, "asm") \
    X(IF, "if") X(ELSE, "else") X(FOR, "for") X(WHILE, "while") X(DO, "do") X(SWITCH, "switch") X(CASE, "case") X(DEFAULT, "default") \
    X(BREAK, "break") X(CONTINUE, "continue") X(RETURN, "return") X(GOTO, "goto") X(TRY, "try") X(CATCH, "catch") X(CO_RETURN, "co_return") \
    X(THIS, "this") X(NULLPTR, "nullptr") X(TRUE, "true") X(FALSE, "false") X(NEW, "new") X(DELETE, "delete") X(THROW, "throw") \
    X(SIZEOF, "sizeof") X(ALIGNOF, "alignof") X(TYPEID, "typeid") X(NOEXCEPT, "noexcept") X(STATIC_CAST, "static_cast") \
    X(DYNAMIC_CAST, "dynamic_cast") X(CONST_CAST, "const_cast") X(REINTERPRET_CAST, "reinterpret_cast") X(CO_AWAIT, "co_await") \
    X(CO_YIELD, "co_yield") X(FUNC, "__func__") X(OFFSETOF, "__builtin_offsetof") X(VA_ARG, "__builtin_va_arg") X(TYPEOF, "__typeof__") \
    X(COMPLEX, "_Complex") X(REAL, "__real__") X(IMAG, "__imag__") X(BIT_CAST, "__builtin_bit_cast") X(NULL_, "__null") X(TRAIT, NULL) X(TRANSFORM, NULL)

enum
{
    K_KW_BEFORE = K_KW - 1,
#define X(name, text) K_##name,
    X0_KEYWORDS(X)
#undef X
    K_LAST
};

// Other spellings of a keyword or an operator.
#define X0_ALIASES(X) \
    X("__const", K_CONST) X("__const__", K_CONST) X("__volatile", K_VOLATILE) X("__volatile__", K_VOLATILE) X("__restrict__", K_RESTRICT) \
    X("__inline", K_INLINE) X("__inline__", K_INLINE) X("__signed", K_SIGNED) X("__signed__", K_SIGNED) X("__thread", K_THREAD_LOCAL) \
    X("__attribute", K_ATTRIBUTE) X("__asm", K_ASM) X("__asm__", K_ASM) X("__alignof__", K_ALIGNOF) X("__alignof", K_ALIGNOF) X("_Alignof", K_ALIGNOF) \
    X("__decltype", K_DECLTYPE) X("typeof", K_TYPEOF) X("__typeof", K_TYPEOF) X("__FUNCTION__", K_FUNC) X("__PRETTY_FUNCTION__", K_FUNC) \
    X("_Static_assert", K_STATIC_ASSERT) X("__complex__", K_COMPLEX) X("__complex", K_COMPLEX) X("__real", K_REAL) X("__imag", K_IMAG) \
    X("_Float128", K_FLOAT128) X("__nullptr", K_NULLPTR) \
    X("and", K_LAND) X("or", K_LOR) X("not", K_LNOT) X("xor", K_BITXOR) X("bitand", K_AMP) X("bitor", K_BITOR) X("compl", K_BITNOT) \
    X("and_eq", K_AND_ASSIGN) X("or_eq", K_OR_ASSIGN) X("xor_eq", K_XOR_ASSIGN) X("not_eq", K_NE)

// The file: this header, kinds[tokens], padding to 4, data[tokens], name_at[names + 1], the names' bytes.
typedef struct X0TapeHeader X0TapeHeader;
struct X0TapeHeader
{
    uint32_t magic;
    uint32_t tokens;
    uint32_t names;
    uint32_t bytes;
};
#define X0_TAPE_MAGIC 0x30584354u
#endif
