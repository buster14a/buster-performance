"""The 30 drawn defects as pairs of rows (PROTOCOL.md, B4). Each function gets a Context (contexts.py), draws what the pair leaves open, and returns a Case.
THIRD is True or False where a third factor was written down in pairs.tsv, and None otherwise."""
import fractions
import re

from contexts import FLOATS, INTEGERS, TYPES, show

PAIRS = {}


class Case:
    def __init__(self, text, check="same", other=None, flags=(), files=(), references=("clang", "gcc"), names=(), link=True):
        self.text = text  # compiled by the compiler under test
        self.check = check  # same, diagnosed, undefined, visibility or time
        self.other = other  # a second unit, always clang's
        self.flags = list(flags)
        self.files = dict(files)
        self.references = references
        self.names = names  # the symbols whose visibility counts
        self.link = link


def pair(identity):
    def add(function):
        PAIRS[identity] = function
        return function

    return add


def name(t):
    return TYPES[t][0]


def small(c, low=0, high=100):
    return c.r.randrange(low, high + 1)


@pair("control")
def control(c, third):
    a, b = c.pick(INTEGERS), c.pick(INTEGERS)
    return Case(c.program([show(c.wrap("%s ^ %s" % (c.operand(a), c.operand(b))))]))


@pair("D-0003")  # a store to a bit-field, beside a member that may not be written
def bit_field_store(c, third):
    t = c.pick(["uint", "int", "ushort", "ulong", "uchar"])
    size = TYPES[t][1]
    width = c.r.randrange(1, max(2, 8 * size - 7)) if size > 1 else c.r.randrange(1, 8)
    side = c.pick(("behind", "before"), "side")
    fields = "unsigned char a; %s b : %d; unsigned char c;" % (name(t), width)
    decl = ["struct S { %s };" % fields, "struct Z { unsigned char a; %s b : %d; };" % (name(t), width)]
    op = c.pick(("=", "+=", "|=", "&=", "^="), "op")
    value = c.operand(t, small(c, 0, 1))
    body = [
        "char *m = mmap(0, 8192, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);",
        "struct S *p = (struct S *)(m + 4096 - %s);" % ("__builtin_offsetof(struct S, c)" if side == "behind" else "1"),
        "mprotect(m%s, 4096, PROT_READ);" % (" + 4096" if side == "behind" else ""),
        "p->b %s %s;" % (op, value),
        show("p->b"),
        show("p->a + p->c"),
    ]
    return Case(c.program(body, decl, headers=("stdio.h", "sys/mman.h")))


@pair("D-0009")  # a float constant right beside the middle of two floats
def float_constant(c, third):
    mantissa, exponent = c.r.randrange(1 << 23, 1 << 24), c.r.randrange(-40, 20)
    middle = (fractions.Fraction(2 * mantissa + 1) * fractions.Fraction(2) ** (exponent - 1))
    beside = middle * (1 + c.pick((1, -1)) * fractions.Fraction(1, 10 ** c.r.randrange(17, 26)))
    if c.pick(("decimal", "hexadecimal"), "spelling") == "decimal":
        scale = 60
        digits = str(int(beside * 10**scale)).rjust(scale + 1, "0")
        text = "%s.%sf" % (digits[:-scale], digits[-scale:].rstrip("0") or "0")
    else:
        text = "0x%x.%sp%df" % (mantissa, c.pick(("7fffffffffff", "800000000001")), exponent)
    v = c.name()
    place = c.pick(("local", "static", "file", "argument", "returned", "member"), "place")
    if place == "local":
        body = ["float %s = %s;" % (v, c.wrap(text, "float"))]
    elif place == "static":
        body = ["static float %s = %s;" % (v, text)]
    elif place == "file":
        c.top.append("float %s = %s;" % (v, text))
        body = []
    elif place == "argument":
        c.params.append(("float %s" % v, text))
        body = []
    elif place == "returned":
        c.top.append("static float %s_f(void) { return %s; }" % (v, text))
        body = ["float %s = %s_f();" % (v, v)]
    else:
        body = ["struct { int a; float f; } %s_s = { 1, %s }; float %s = %s_s.f;" % (v, text, v, v)]
    body += ["unsigned %s_b; __builtin_memcpy(&%s_b, &%s, 4);" % (v, v, v), show("%s_b" % v)]
    return Case(c.program(body))


@pair("D-0017")  # -include of a file that isn't there
def missing_include(c, third):
    t = c.pick(INTEGERS)
    text = c.program([show(c.wrap(c.operand(t)))])
    flags = ["-include", "%s.h" % c.name("missing")]
    if c.chance(2):
        flags = ["-DUNUSED=1"] + flags
    if c.chance(2):
        flags += ["-I."]
    return Case(text, "diagnosed", flags=flags)


@pair("D-0023")  # _Atomic of a pointer to a function
def atomic_function_pointer(c, third):
    t, u = c.pick(INTEGERS), c.pick(INTEGERS)
    f, v = c.name("g"), c.name()
    c.top.append("static %s %s(%s x) { return (%s)(x ^ 5); }" % (name(t), f, name(u), name(t)))
    how = c.pick(("specifier", "typedef", "qualifier"), "spelling")
    if how == "typedef":
        c.top.append("typedef %s (*%s_t)(%s);" % (name(t), v, name(u)))
    declared = {"specifier": "_Atomic(%s (*)(%s)) %s" % (name(t), name(u), v), "typedef": "_Atomic(%s_t) %s" % (v, v), "qualifier": "%s (*_Atomic %s)(%s)" % (name(t), v, name(u))}[how]
    place = c.pick(("local", "assigned", "static", "file", "parameter"), "place")
    body = []
    if place == "local":
        body = ["%s = %s;" % (declared, f)]
    elif place == "assigned":
        body = ["%s;" % declared, "%s = %s;" % (v, f)]
    elif place == "static":
        body = ["static %s = %s;" % (declared, f)]
    elif place == "file":
        c.top.append("static %s = %s;" % (declared, f))
    else:
        c.params.append((declared, f))
    body.append(show(c.wrap("%s(%s)" % (v, c.operand(u)), name(t))))
    return Case(c.program(body))


@pair("D-0025")  # a call in the branch of an if whose condition is a constant zero
def constant_false_if(c, third):
    condition = c.pick(("0", "OFF", "(0)", "NEVER", "sizeof(int) == 3", "!1", "1 - 1", "0 && one", "0u", "2 < 1"), "condition")
    decl = ["#define OFF 0", "enum { NEVER = 0 };", "int missing(int);"]
    call = "sum += missing(%s);" % c.operand("int")
    body = ["if (%s)%s" % (condition, " { %s }" % call if c.chance(2) else " " + call)]
    if c.chance(2):
        body[0] += " else { sum += 1; }"
    return Case(c.program(body, decl), "undefined", link=False)


@pair("D-0026")  # a declaration that is reached again, whose initializer reads its own object
def declaration_again(c, third):
    t = c.pick(["int", "uint", "long", "ulong", "short", "char"])
    n = c.r.randrange(2, 7)
    k, at = c.r.randrange(n), c.r.randrange(1, n)
    v, i, label = c.name(), c.name("n"), c.name("again")
    kind = c.pick(("struct", "array"), "aggregate")
    if kind == "struct":
        head = "struct { %s } %s" % (" ".join("%s m%d;" % (name(t), j) for j in range(n)), v)
        member = lambda j: "%s.m%d" % (v, j)
    else:
        head = "%s %s[%d]" % (name(t), v, n)
        member = lambda j: "%s[%d]" % (v, j)
    values = [str(small(c)) for _ in range(n)]
    values[k] = "%s != 0 ? %s : 1" % (i, c.wrap("%s + 1" % member(at)))
    if c.chance(2):
        values = values[: max(k + 1, c.r.randrange(1, n + 1))]
    body = ["int %s = 0;" % i, "%s:;" % label, "%s = { %s };" % (head, ", ".join(values)), show(member(k)), "if (++%s < %d) { goto %s; }" % (i, c.r.randrange(2, 5), label)]
    return Case(c.program(body))


@pair("D-0032")  # an extern declaration inside a block, under #pragma GCC visibility push(hidden)
def block_extern_hidden(c, third):
    v = c.name("e")
    kind = c.pick(("object", "function", "array"), "kind")
    declared = {"object": "extern int %s;", "function": "extern int %s(int);", "array": "extern int %s[4];"}[kind] % v
    used = {"object": v, "function": "%s(%s)" % (v, c.operand("int")), "array": "%s[1]" % v}[kind]
    body = [declared, show(c.wrap(used, "int"))]
    text = c.program(body, ["#pragma GCC visibility push(%s)" % "hidden"])
    text = text.replace("int main(void)", "#pragma GCC visibility pop\nint main(void)")
    return Case(text, "visibility", names=(v,), link=False)


@pair("D-0042")  # an if whose condition is a constant zero of 128 bits
def constant_false_128(c, third):
    condition = c.pick(("(__int128)0", "(unsigned __int128)0", "(__int128)1 - 1", "0 * (__int128)3", "(__int128)5 >> 70", "ZERO128"), "condition")
    decl = ["#define ZERO128 ((__int128)0)", "int missing(int);"]
    call = "sum += missing(%s);" % c.operand("int")
    body = ["if (%s)%s" % (condition, " { %s }" % call if c.chance(2) else " " + call)]
    if c.chance(2):
        body[0] += " else { sum += 1; }"
    return Case(c.program(body, decl), "undefined", link=False)


@pair("D-0044")  # an initializer longer than a tile, and a declarator behind it
def long_initializer(c, third):
    t = c.pick(["int", "uint", "long", "short", "char", "double"])
    n = c.r.randrange(25000, 30001)
    v, w = c.name(), c.name()
    behind = c.pick(("%s = 3" % w, w, "*%s = 0" % w, "%s[2] = { 3, 4 }" % w), "behind")
    seen = {"%s = 3" % w: w, w: "sizeof %s" % w, "*%s = 0" % w: "%s == 0" % w, "%s[2] = { 3, 4 }" % w: "%s[1]" % w}[behind]
    start = c.r.randrange(100)
    text = "%s %s[] = { %s }, %s;" % (name(t), v, ", ".join(str((start + i) & 63) for i in range(n)), behind)
    place = c.pick(("file", "file static", "static", "local"), "place")
    body = [show("%s[%d]" % (v, n - 1)), show("sizeof %s" % v), show(seen)]
    if place.startswith("file"):
        c.top.append(("static " if place != "file" else "") + text)
    else:
        body = [("static " if place == "static" else "") + text] + body
    return Case(c.program(body))


TOKEN = re.compile(r"\s+|//[^\n]*|[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'|\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|##|[^\s\w]")


def tokens(text):
    """How many tokens a text without directives has."""
    return sum(1 for m in TOKEN.finditer(text) if not m.group(0).isspace() and not m.group(0).startswith("//"))


TILE = 49152


@pair("D-0045")  # an old-style function that returns a pointer to a function, and a tile that ends in its head
def tile_in_old_head(c, third):
    n = c.r.randrange(1, 4)
    types = [c.pick(["char", "int", "long", "short", "double", "uchar"]) for _ in range(n)]
    ps = [c.name("k") for _ in range(n)]
    v, g = c.name("factory"), c.name("g")
    gap = c.pick((" ", "\n", " " * 128), "gap")
    lead = "static int %s(int n) { return n; }\n" % g
    head = "int (*%s(%s))(int) %s" % (v, ", ".join(ps), " ".join("%s %s;" % (name(t), p) for t, p in zip(types, ps)))
    offset = c.r.randrange(tokens(head) + 1)
    c.log.append("cut=%d of %d" % (offset, tokens(head)))
    room = TILE - tokens(lead) - offset
    fives = next(b for b in range(4) if (room - 5 * b) % 4 == 0)
    filler = "".join("extern int e%d;\n" % i for i in range((room - 5 * fives) // 4)) + "".join("extern int const x%d;\n" % i for i in range(fives))
    front = filler + lead + head + gap + "{ return %s ? %s : 0; }\n" % (ps[0], g)
    arguments = ", ".join("(%s)%d" % (name(t), small(c, 1, 50)) for t in types)
    return Case(front + c.program([show("%s(%s)(%d)" % (v, arguments, small(c)))]))


@pair("D-0052")  # __builtin_complex in a static initializer
def builtin_complex(c, third):
    t = c.pick(FLOATS)
    s = {"float": "f", "double": "", "ldouble": "L"}[t]
    value = "__builtin_complex(%.2f%s, %s%.2f%s)" % (small(c) + 0.5, s, "-" if c.chance(2) else "", small(c) + 0.25, s)
    v = c.name()
    kind = c.pick(("scalar", "element", "member"), "object")
    text = {"scalar": "%s _Complex %s = %s;" % (name(t), v, c.wrap(value, allowed=("none", "parentheses"))), "element": "%s _Complex %s[2] = { 0, %s };" % (name(t), v, value), "member": "struct { int n; %s _Complex z; } %s = { 1, %s };" % (name(t), v, value)}[kind]
    seen = {"scalar": v, "element": "%s[1]" % v, "member": "%s.z" % v}[kind]
    place = c.pick(("file", "file static", "static"), "place")
    body = [show("__real__ %s" % seen, "double"), show("__imag__ %s" % seen, "double")]
    if place == "file":
        c.top.append(text)
    elif place == "file static":
        c.top.append("static " + text)
    else:
        body = ["static " + text] + body
    return Case(c.program(body))


@pair("D-0053")  # a long double _Complex that a function with a cleanup returns. Third: the cleanup calls such a function itself
def complex_and_cleanup(c, third):
    k = c.r.randrange(1, 8)
    count = c.r.randrange(1, 4)
    re_, im = small(c) + 0.5, small(c) + 0.25
    inner = "if (*n > 0) { volatile Z child = make(*n - 1); (void)child; }" if third else "logged += *n;"
    decl = ["typedef long double _Complex Z;", "static int logged;", "Z make(int n);", "static void done(int *n) { %s }" % inner]
    guards = " ".join("int d%d __attribute__((cleanup(done))) = n%s;" % (i, "" if i == 0 else " > 0") for i in range(count if not third else 1))
    decl.append("Z make(int n) { %s return %.2fL + %.2fiL; }" % (guards, re_, im))
    v = c.name()
    body = ["Z %s = make(%s);" % (v, c.operand("int", k)), show("__real__ %s" % v, "double"), show("__imag__ %s" % v, "double"), show("logged")]
    return Case(c.program(body, decl))


@pair("D-0059")  # a floating value to an unsigned 64-bit type, exact, and the flags it raises
def conversion_flags(c, third):
    t = c.pick(("float", "double"))
    u = c.pick(("ulong", "ullong"))
    value = c.pick(("0.0", "1.0", "2.0", "7.0", "1024.0", "4611686018427387904.0", "9223372036854775808.0", "13835058055282163712.0"), "value")
    v, w = c.name(), c.name()
    place = c.pick(("file", "local"), "place")
    decl = ["#pragma STDC FENV_ACCESS ON"]
    line = "volatile %s %s = %s;" % (name(t), v, value)
    body = []
    if place == "file":
        decl.append("static " + line)
    else:
        body.append(line)
    body += ["feclearexcept(FE_ALL_EXCEPT);", "volatile %s %s = %s;" % (name(u), w, c.wrap("(%s)%s" % (name(u), v), allowed=("none", "parentheses"))), "int %s_f = fetestexcept(FE_ALL_EXCEPT);" % w, show(w, "unsigned long"), show("%s_f" % w)]
    return Case(c.program(body, decl, headers=("stdio.h", "fenv.h")))


@pair("D-0076")  # a macro that forms a call while its own expansion is read again. Third: the called macro's body names the first one
def formed_call(c, third):
    a, b, d = small(c, 1, 9), small(c, 1, 9), small(c, 1, 9)
    op = c.pick("+-*^")
    levels = c.r.randrange(1, 4)
    decl = ["int F(int n) { return n + 1000; }", "int G(int n) { return n * 10; }", "#define ID(x) x"]
    decl += ["#define ARGS (%d)" % a if c.chance(2) else "#define ARGS ( %d )" % a, "#define F(n) %sG ARGS" % c.pick(("", "%d + " % d), "front")]
    decl += ["#define G(a) (a %s %s)" % (op, "F(%d)" % b if third else str(b))]
    call = "F(%d)" % d
    for _ in range(levels):
        call = "ID(%s)" % call
    return Case(c.program([show(c.wrap(call, "int"))], decl))


ORDERS = ("order()", "(sum++, __ATOMIC_RELAXED)", "orders[at++ & 1]")
ATOMICS = ("load_n", "store_n", "exchange_n", "fetch_add", "fetch_sub", "fetch_or", "fetch_and", "fetch_xor", "add_fetch", "sub_fetch", "or_fetch", "and_fetch", "xor_fetch", "compare_exchange_n")


def atomic_call(c, t, v, order, operand):
    """An atomic builtin on V, and what it gives."""
    op = c.pick(ATOMICS, "builtin")
    if op == "load_n":
        return "__atomic_load_n(&%s, %s)" % (v, order)
    if op == "store_n":
        return "(__atomic_store_n(&%s, %s, %s), 1)" % (v, operand, order)
    if op == "compare_exchange_n":
        return "__atomic_compare_exchange_n(&%s, &%s_e, %s, 0, %s, 0)" % (v, v, operand, order)
    return "__atomic_%s(&%s, %s, %s)" % (op, v, operand, order)


@pair("D-0088")  # an atomic builtin whose memory order has a side effect
def order_side_effect(c, third):
    t = c.pick(INTEGERS)
    v = c.name()
    decl = ["static int calls, at;", "static int orders[2];", "static int order(void) { ++calls; return __ATOMIC_RELAXED; }"]
    where = c.pick(("local", "file"), "object")
    objects = "%s %s = %s, %s_e = %s;" % (name(t), v, c.literal(t, small(c)), v, c.literal(t, small(c)))
    body = []
    if where == "file":
        c.top.append("static " + objects)
    else:
        body = [objects]
    body += [show(c.wrap(atomic_call(c, t, v, c.pick(ORDERS, "order"), c.operand(t)), allowed=("none", "parentheses", "comma"))), show(v), show("calls * 10 + at")]
    return Case(c.program(body, decl))


@pair("D-0089")  # an atomic builtin on an integer, and an operand of a floating type
def atomic_float_operand(c, third):
    t, u = c.pick(INTEGERS), c.pick(FLOATS)
    v = c.name()
    objects = "%s %s = %s, %s_e = %s;" % (name(t), v, c.literal(t, small(c)), v, c.literal(t, small(c)))
    text = atomic_call(c, t, v, "0", c.operand(u, small(c) + 0.75))
    if "load_n" in text:
        text = "__atomic_exchange_n(&%s, %s, 0)" % (v, c.operand(u, small(c) + 0.75))
    return Case(c.program([objects, show(text), show(v)]))


@pair("D-0092")  # __attribute__((packed)) on an enum
def packed_enum(c, third):
    v, w = c.name("E"), c.name()
    names = [c.name("c") for _ in range(c.r.randrange(1, 5))]
    ranges = c.pick(((0, 100), (0, 255), (-128, 127), (0, 65535), (-40000, 40000)), "range")
    values = [c.r.randrange(ranges[0], ranges[1] + 1) for _ in names]
    listed = ", ".join("%s = %d" % (n, x) if c.chance(2) or i == 0 else n for i, (n, x) in enumerate(zip(names, values)))
    text = "enum __attribute__((packed)) %s { %s };" % (v, listed) if c.chance(2) else "enum %s { %s } __attribute__((packed));" % (v, listed)
    member = "struct { char a; enum %s e; char b; } %s = { 1, %s, 2 };" % (v, w, c.pick(names))
    body = [show("sizeof(enum %s)" % v), "%s" % member, show("sizeof %s" % w), show(c.wrap("%s.e" % w))]
    if c.pick(("file", "block"), "scope") == "file":
        c.top.append(text)
    else:
        body = [text] + body
    return Case(c.program(body))


@pair("D-0093")  # a parameter in the size of a later one
def parameter_in_size(c, third):
    t, u = c.pick(["int", "long", "char", "uint", "short"]), c.pick(INTEGERS)
    f = c.name("g")
    size = c.pick(("sizeof n", "sizeof(n)", "n", "n + 1", "2 * sizeof n", "static sizeof n", "(int)sizeof n"), "size")
    between = c.pick(("", "double x, "), "between")
    head = "%s %s(%s n, %s%s m[%s])" % (name(u), f, name(t), between, name(u), size)
    pre = head + ";\n" if c.chance(3) else ""
    c.top.append(pre + "static " * bool(not pre and c.chance(2)) + head + " { return m[%s]; }" % c.pick(("0", "n - n", "1")))
    v = c.name()
    values = ", ".join(c.literal(u, c.number(u)) for _ in range(3))
    body = ["%s %s[32] = { %s };" % (name(u), v, values), show("%s(%s, %s%s)" % (f, c.operand(t, small(c, 1, 8)), "1.5, " if between else "", v))]
    return Case(c.program(body))


@pair("D-0094")  # a cast to a union in a static initializer
def union_cast(c, third):
    types = c.r.sample(INTEGERS + FLOATS, c.r.randrange(2, 5))
    at = c.r.randrange(len(types))
    v, w = c.name("U"), c.name()
    c.top.append("union %s { %s };" % (v, " ".join("%s m%d;" % (name(t), i) for i, t in enumerate(types))))
    t = types[at]
    value = "(union %s)%s" % (v, c.literal(t, c.number(t)))
    kind = c.pick(("scalar", "element", "member"), "object")
    text = {"scalar": "union %s %s = %s;" % (v, w, value), "element": "union %s %s[2] = { %s };" % (v, w, value), "member": "struct { int n; union %s u; } %s = { 1, %s };" % (v, w, value)}[kind]
    seen = {"scalar": w, "element": "%s[0]" % w, "member": "%s.u" % w}[kind] + ".m%d" % at
    place = c.pick(("file", "file static", "static"), "place")
    body = [show(seen, "double" if t in FLOATS else "long long")]
    if place == "file":
        c.top.append(text)
    elif place == "file static":
        c.top.append("static " + text)
    else:
        body = ["static " + text] + body
    return Case(c.program(body))


@pair("D-0100")  # an array without a size, and an element with a comma in parentheses
def comma_in_element(c, third):
    t = c.pick(INTEGERS)
    n = c.r.randrange(1, 6)
    at = c.r.randrange(n)
    values = [c.operand(t) for _ in range(n)]
    kind = c.pick(("call", "comma"), "element")
    if kind == "call":
        c.top.append("static %s pick(%s a, %s b) { return a; }" % (name(t), name(t), name(t)))
        values[at] = "pick(%s, %s)" % (values[at], c.operand(t))
    else:
        values[at] = "(%s, %s)" % (c.operand(t), values[at])
    v = c.name()
    listed = ", ".join(values) + ("," if c.chance(4) else "")
    if c.pick(("variable", "literal"), "array") == "variable":
        body = ["%s %s[] = { %s };" % (name(t), v, listed), show("sizeof %s / sizeof %s[0]" % (v, v)), show("%s[%d]" % (v, n - 1)), show("%s[%d]" % (v, at))]
    else:
        body = [show("sizeof((%s[]){ %s }) / sizeof(%s)" % (name(t), listed, name(t))), show("((%s[]){ %s })[%d]" % (name(t), listed, n - 1))]
    return Case(c.program(body))


@pair("D-0109")  # #pragma pack: pushes with names, and a pop by name
def pack_pop_by_name(c, third):
    n = c.r.randrange(2, 5)
    names = [c.name("frame") for _ in range(n)]
    lines = ["#pragma pack(push, %s, %d)" % (x, c.pick((1, 2, 4, 8))) for x in names]
    lines.append("#pragma pack(pop, %s)" % c.pick(names[:-1]))
    v = c.name("S")
    members = ["%s m%d;" % (name(c.pick(INTEGERS + ["double"])), i) for i in range(c.r.randrange(2, 5))]
    lines.append("struct %s { char c; %s };" % (v, " ".join(members)))
    lines += ["#pragma pack()"]
    body = [show("sizeof(struct %s)" % v), show("__builtin_offsetof(struct %s, m%d)" % (v, len(members) - 1))]
    return Case(c.program(body, lines))


@pair("D-0112")  # an automatic array without a size, of a struct with an anonymous struct in it. Third: that struct has braces of its own
def anonymous_member_array(c, third):
    t = c.pick(["int", "short", "long", "uint"])
    inner = c.r.randrange(1, 4)
    count = c.r.randrange(1, 4)
    v, w = c.name("B"), c.name()
    c.top.append("struct %s { %s q; struct { %s }; %s z; };" % (v, name(t), " ".join("%s x%d;" % (name(t), i) for i in range(inner)), name(t)))
    values = []
    for _ in range(count):
        one = [str(small(c)) for _ in range(inner)]
        values += [str(small(c))] + (["{ %s }" % ", ".join(one)] if third else one) + [str(small(c))]
    body = ["struct %s %s[] = { %s };" % (v, w, ", ".join(values)), show("sizeof %s / sizeof %s[0]" % (w, w)), show("%s[%d].z" % (w, count - 1)), show("%s[%d].x0" % (w, count - 1))]
    return Case(c.program(body))


@pair("D-0113")  # a union with unnamed bit-fields in it, and an initializer for it without braces
def unnamed_bits_no_braces(c, third):
    v, w = c.name("Reg"), c.name()
    gap, wide = c.r.randrange(1, 9), c.r.randrange(1, 9)
    bits = "struct { unsigned : %d; unsigned mode : %d; unsigned : %d; unsigned rate : 4; };" % (gap, wide, c.r.randrange(1, 9))
    first = c.pick(("raw", "bits"), "first")
    c.top.append("union %s { %s };" % (v, "unsigned raw; " + bits if first == "raw" else bits + " unsigned raw;"))
    c.top.append("struct %s_d { union %s r; int next; int last; };" % (v, v))
    values = [small(c, 0, 1)] + ([] if first == "raw" else [small(c, 0, 15)]) + [small(c), small(c)]
    count = c.r.randrange(1, 3)
    text = "struct %s_d %s[%d] = { %s };" % (v, w, count, ", ".join(str(x) for x in values * count))
    place = c.pick(("file", "static", "local"), "place")
    seen = "%s[%d]" % (w, count - 1)
    body = [show("%s.r.%s" % (seen, "raw" if first == "raw" else "mode")), show("%s.next" % seen), show("%s.last" % seen)]
    if place == "file":
        c.top.append(text)
    else:
        body = [("static " if place == "static" else "") + text] + body
    return Case(c.program(body))


@pair("D-0114")  # a _Complex member with both parts in braces (clang's extension)
def complex_in_braces(c, third):
    t = c.pick(FLOATS)
    v, w = c.name("C"), c.name()
    lead = c.pick(("", "int k; "), "in front")
    layout = "struct %s { %s%s _Complex z; int n; };" % (v, lead, name(t))
    re_, im, n = small(c) + 0.5, small(c) + 0.25, small(c)
    decl = [layout, "int look(const void *);"]
    values = "{ %s{ %s, %s }, %d }" % ("1, " if lead else "", c.operand(t, re_), c.operand(t, im), n)
    body = ["struct %s %s = %s;" % (v, w, values), show("look(&%s)" % w)]
    other = layout + "\nint look(const void *p) { const struct %s *q = p; return (__real__ q->z == %s) + 2 * (__imag__ q->z == %s) + 4 * (q->n == %d); }\n" % (v, re_, im, n)
    return Case(c.program(body, decl), other=other, references=("clang",))


@pair("D-0120")  # a struct nested deeper than 32 levels, passed by value
def deep_struct(c, third):
    depth = c.r.randrange(33, 49)
    t = c.pick(["int", "char", "long", "float", "double", "short"])
    shape = ["struct T0 { %s value; };" % name(t)] + ["struct T%d { struct T%d a; };" % (i, i - 1) for i in range(1, depth)]
    before = c.pick(("", "long lead, "), "in front")
    head = "int take(%sstruct T%d v, int tail)" % (before, depth - 1)
    path = ".a" * (depth - 1) + ".value"
    value, tail = small(c), small(c)
    text = "\n".join(shape) + "\n" + head + " { return (int)v%s * 1000 + tail; }\n" % path
    other = c.program(["struct T%d deep; deep%s = %d;" % (depth - 1, path, value), show("take(%sdeep, %d)" % ("9, " if before else "", tail))], shape + [head + ";"])
    return Case(text, other=other)


@pair("D-0121")  # more than 65,536 floating constants in a unit
def many_constants(c, third):
    t = c.pick(FLOATS)
    s = {"float": "f", "double": "", "ldouble": "L"}[t]
    n = c.r.randrange(65537, 68001)
    v = c.name()
    kind = c.pick(("one array", "several"), "shape")
    if kind == "one array":
        c.top.append("static %s %s[] = { %s };" % (name(t), v, ", ".join("%d.5%s" % (i, s) for i in range(n))))
        seen = "%s[%d]" % (v, n - 1)
    else:
        parts = 8
        each = n // parts + 1
        for p in range(parts):
            c.top.append("static %s %s_%d[] = { %s };" % (name(t), v, p, ", ".join("%d.5%s" % (p * each + i, s) for i in range(each))))
        seen = "%s_%d[%d]" % (v, parts - 1, each - 1)
    return Case(c.program([show(seen, "double")]))


@pair("D-0122")  # operands that aren't evaluated, 14 to 16 deep in each other
def deep_unevaluated(c, third):
    depth = c.r.randrange(14, 17)
    forms = (
        "(int)sizeof(char[(int)(1.5 * 2) + (%s ? 3 : 2)])",
        "_Generic((char (*)[%s])0, char (*)[3]: 3, default: 3)",
        "(int)sizeof((char[%s ? 3 : 2]){ 0 })",
        "(__typeof__(%s))3",
    )
    mixed = c.pick(("one form", "mixed"), "forms")
    one = c.pick(forms)
    text = "3"
    for _ in range(depth):
        text = (one if mixed == "one form" else c.r.choice(forms)) % text
    return Case(c.program([show(text)]), "time")


@pair("D-0125")  # , ## __VA_ARGS__ and a macro call in its argument
def comma_paste(c, third):
    named = c.pick((("a, ...", "[a, ## __VA_ARGS__]"), ("a, ...", "PUT(a, 1, ## __VA_ARGS__)"), ("a, rest...", "<a, ## rest>")), "form")
    x, y, z = c.name("x"), c.name("y"), c.name("z")
    decl = ["#define S_(...) #__VA_ARGS__", "#define S(...) S_(__VA_ARGS__)", "#define PUT(%s) %s" % named, "#define %s %d" % (z, small(c))]
    inside = c.pick(("PUT(%s)" % y, "PUT(%s, %s)" % (y, z), "PUT(%s, PUT(%s, 1))" % (y, z)), "argument")
    v = c.name()
    return Case(c.program(["const char *%s = S(PUT(%s, %s));" % (v, x, inside), show(v, "string")], decl))


@pair("D-0128")  # a static pointer that gets a string literal through a const pointer, and a comparison of the two
def literal_through_const(c, third):
    v, w = c.name("text"), c.name("kept")
    word = "".join(c.r.choice("abcdefgh ") for _ in range(c.r.randrange(1, 12)))
    first = c.pick(("const char *const %s = \"%s\";", "static const char *const %s = \"%s\";", "const char *const %s = (\"%s\");"), "first") % (v, word)
    step = c.pick((0, 0, 1), "step")
    body = [first, "static const char *%s = %s%s;" % (w, v, " + %d" % step if step else ""), show("%s == %s%s" % (w, v, " + %d" % step if step else "")), show("%s[0]" % w)]
    return Case(c.program(body))


@pair("D-0131")  # intrinsics that both references have, and Buster doesn't
def missing_intrinsic(c, third):
    v = c.name()
    call = c.pick(("_mm_pause();", "_mm_lfence();", "_mm_mfence();", "_mm_sfence();", "_mm_clflush(&%s);" % v, "sum += (int)_mm_getcsr();", "_mm_setcsr(0x1f80);"), "intrinsic")
    return Case(c.program(["int %s = 1; (void)%s;" % (v, v), call], headers=("x86intrin.h",)), "undefined", link=False)
