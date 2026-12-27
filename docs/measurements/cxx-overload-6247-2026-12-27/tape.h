// Native little-endian x86-64. The Clang answer is deliberately in another file.
#include <stdint.h>

typedef uint32_t Ty;
enum
{
    Const = 1,
    Volatile = 2,
    Cv = 3,
    Lref = 4,
    Rref = 8,
    Ref = 12,
    Zero = 16,
    Shift = 5,
    MaxArgs = 8,
    MaxVars = 4,
    MaxSet = 128,
    Magic = 0x62470001
};

enum
{
    Opaque,
    Boolean,
    SmallInt,
    Int,
    Integer,
    Float,
    Double,
    Real,
    Nullptr,
    Pointer,
    Array,
    Void,
    Record,
    Variable,
    Dependent
};

typedef struct TapeType TapeType;
struct TapeType
{
    Ty element;              // pointee, decay type or the argument of a unary class template
    uint32_t head;           // class template identity, if known
    Ty pointer[4];           // inverse map indexed by pointee cv
    uint8_t kind;
    uint8_t bases;
    uint8_t var;
    uint8_t reserved;
};

enum
{
    Method = 1,
    Template = 2,
    Pack = 4,
    Ellipsis = 8,
    Restricted = 16,
    OtherParam = 32,
    ReturnCheck = 64
};

typedef struct Candidate Candidate;
struct Candidate
{
    uint32_t id;
    uint32_t params;
    uint16_t least;
    uint16_t count;
    uint8_t flags;
    uint8_t object;
    uint16_t vars;
};

enum
{
    FunctionCall,
    MemberCall,
    OperatorCall,
    ConstructorCall
};

typedef struct Call Call;
struct Call
{
    uint32_t first;
    uint32_t args;
    Ty object;
    uint16_t count;
    uint16_t argc;
    uint16_t explicit_count;
    uint8_t kind;
    uint8_t list;
};

typedef struct Header Header;
struct Header
{
    uint32_t magic;
    uint32_t calls;
    uint32_t candidates;
    uint32_t terms;
    uint32_t types;
};
