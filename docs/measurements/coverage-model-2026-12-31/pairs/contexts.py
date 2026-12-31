"""The random contexts of the pilot on pairs (PROTOCOL.md, B4). A pair (pairs.py) says what its two rows are, and a Context draws everything else.

Every choice has equal weight unless a table here says otherwise:
  values      0, 1, -1, 2, 7, the type's least and greatest value, a random small one, a random one of the type's width
  operands    constant, local, parameter, file-scope static, volatile local, member, array element, pointed to, returned by a call
  wrappers    none, parentheses, a cast to the expression's own type, a comma expression; a pair names those that it allows
  pending     0 to 4 operands that wait to the left, joined by + - ^ |
  statements  0 to 3 before the pair and 0 to 3 behind it, each one of six kinds
  nesting     0 to 3 blocks around it: a block, a for, a do, a while or an if that runs once
  function    static or not, called once or twice

A program prints the pair's observations on lines that start with `P `, and the sum of its other statements on a line that starts with `S `.
"""
import random

# name: (spelling, bytes, signed, kind)
TYPES = {
    "bool": ("_Bool", 1, False, "bool"),
    "char": ("char", 1, True, "int"),
    "schar": ("signed char", 1, True, "int"),
    "uchar": ("unsigned char", 1, False, "int"),
    "short": ("short", 2, True, "int"),
    "ushort": ("unsigned short", 2, False, "int"),
    "int": ("int", 4, True, "int"),
    "uint": ("unsigned int", 4, False, "int"),
    "long": ("long", 8, True, "int"),
    "ulong": ("unsigned long", 8, False, "int"),
    "llong": ("long long", 8, True, "int"),
    "ullong": ("unsigned long long", 8, False, "int"),
    "float": ("float", 4, True, "float"),
    "double": ("double", 8, True, "float"),
    "ldouble": ("long double", 16, True, "float"),
}
INTEGERS = [n for n, t in TYPES.items() if t[3] == "int"]
FLOATS = ["float", "double", "ldouble"]


class Context:
    def __init__(self, seed):
        self.r = random.Random(seed)
        self.count = 0
        self.top = []  # file scope, in front of the function
        self.locals = []  # at the function's start
        self.params = []  # (declaration, argument)
        self.log = []  # the choices, for the report

    # Names and numbers -----------------------------------------------------------------------------------------------

    def name(self, stem="v"):
        self.count += 1
        return "%s%d" % (stem, self.count)

    def pick(self, choices, label=None):
        chosen = self.r.choice(list(choices))
        if label:
            self.log.append("%s=%s" % (label, chosen))
        return chosen

    def chance(self, n):
        return self.r.randrange(n) == 0

    def number(self, name):
        """A value of the type, as a Python number."""
        spelling, size, signed, kind = TYPES[name]
        if kind == "bool":
            return self.r.randrange(2)
        if kind == "float":
            return self.pick([0.0, 1.0, -1.0, 0.5, 2.0, 7.25, -3.5, 1024.0, float(self.r.randrange(-1000, 1000))])
        low = -(1 << (8 * size - 1)) if signed else 0
        high = (1 << (8 * size - (1 if signed else 0))) - 1
        value = self.pick([0, 1, -1, 2, 7, low, high, self.r.randrange(-100, 101), self.r.randrange(low, high + 1)])
        return value if low <= value <= high else value & high

    @staticmethod
    def literal(name, value):
        spelling, size, signed, kind = TYPES[name]
        if kind == "float":
            return "(%s)%r" % (spelling, value) if name != "double" else "(%r)" % value
        if kind == "int" and signed and value == -(1 << (8 * size - 1)):
            return "((%s)(-%dL - 1))" % (spelling, -(value + 1))
        suffix = "" if size < 8 and value <= 0x7FFFFFFF else "L" if signed else "UL"
        return "((%s)%d%s)" % (spelling, value, suffix)

    # Operands --------------------------------------------------------------------------------------------------------

    def operand(self, name, value=None, forms=None):
        """An lvalue or a value of the type with VALUE, in one of nine forms. Returns the expression."""
        if value is None:
            value = self.number(name)
        spelling = TYPES[name][0]
        text = self.literal(name, value)
        form = self.pick(forms or ("constant", "local", "parameter", "global", "volatile", "member", "element", "pointed", "call"), "operand")
        v = self.name()
        if form == "constant":
            return text
        if form == "local":
            self.locals.append("%s %s = %s;" % (spelling, v, text))
            return v
        if form == "parameter":
            self.params.append(("%s %s" % (spelling, v), text))
            return v
        if form == "global":
            self.top.append("static %s %s = %s;" % (spelling, v, text))
            return v
        if form == "volatile":
            self.locals.append("volatile %s %s = %s;" % (spelling, v, text))
            return v
        if form == "member":
            self.locals.append("struct { char c; %s m; } %s = { 1, %s };" % (spelling, v, text))
            return "%s.m" % v
        if form == "element":
            at = self.r.randrange(3)
            self.locals.append("%s %s[3] = { %s };" % (spelling, v, ", ".join(text if i == at else self.literal(name, 0) for i in range(3))))
            return "%s[%d]" % (v, at)
        if form == "pointed":
            self.locals.append("%s %s_o = %s; %s *%s = &%s_o;" % (spelling, v, text, spelling, v, v))
            return "(*%s)" % v
        self.top.append("static %s %s(void) { return %s; }" % (spelling, v, text))
        return "%s()" % v

    def wrap(self, expression, spelling=None, allowed=("none", "parentheses", "cast", "comma")):
        how = self.pick([a for a in allowed if a != "cast" or spelling], "wrapper")
        if how == "none":
            return expression
        if how == "parentheses":
            return "(%s)" % expression
        if how == "cast":
            return "((%s)(%s))" % (spelling, expression)
        return "(0, %s)" % expression

    def pending(self, expression):
        """EXPRESSION, an integer, with up to four operands that wait to its left. The result is an unsigned long."""
        text = "(unsigned long)(%s)" % expression
        for _ in range(self.pick(range(5), "pending")):
            text = "(%s %s (%s))" % (self.operand("ulong", self.r.randrange(1000)), self.pick("+-^|"), text)
        return text

    # Statements ------------------------------------------------------------------------------------------------------

    def filler(self):
        v = self.name("t")
        kind = self.r.randrange(6)
        n = self.r.randrange(1, 9)
        return (
            "int %s = %d; %s += 2; sum += %s;" % (v, n, v, v),
            "if (sum > %d) { sum -= %d; } else { sum += 1; }" % (n, n),
            "for (int %s = 0; %s < %d; %s++) { sum += %s; }" % (v, v, n, v, v),
            "{ unsigned %s[2] = { %du, 1u }; sum += (int)(%s[0] ^ %s[1]); }" % (v, n, v, v),
            "sum = add(sum, %d);" % n,
            "switch (sum & 3) { case 0: sum += %d; break; case 1: sum -= 1; break; default: sum ^= 1; }" % n,
        )[kind]

    def fillers(self):
        return [self.filler() for _ in range(self.pick(range(4), "statements"))]

    def nest(self, lines):
        for _ in range(self.pick(range(4), "depth")):
            v = self.name("k")
            head, tail = self.pick(
                (
                    ("{", "}"),
                    ("for (int %s = 0; %s < 1; %s++) {" % (v, v, v), "}"),
                    ("do {", "} while (0);"),
                    ("int %s = 1; while (%s--) {" % (v, v), "}"),
                    ("if (one) {", "}"),
                )
            )
            lines = [head] + ["    " + line for line in lines] + [tail]
        return lines

    # The program -----------------------------------------------------------------------------------------------------

    def program(self, body, declarations=(), headers=(), arguments=()):
        """BODY, the pair's lines, in a function with all that the context drew. DECLARATIONS stand at file scope."""
        before, after = self.fillers(), self.fillers()
        inside = self.nest(list(body))
        params = self.params + list(arguments)
        calls = "f(%s);" % ", ".join(a for _, a in params)
        lines = ["#include <%s>" % h for h in headers]
        lines += ["int printf(const char *, ...);"] if "stdio.h" not in headers else []
        lines += ["static int sum;", "static int one = 1;", "static int add(int a, int b) { return a + b; }"]
        lines += list(declarations) + self.top
        lines += ["%svoid f(%s)" % (self.pick(("static ", ""), "static"), ", ".join(d for d, _ in params) or "void"), "{"]
        lines += ["    " + line for line in self.locals + before + inside + after]
        lines += ["}", "int main(void)", "{", "    " + calls]
        lines += ["    " + calls] if self.chance(2) else []
        lines += ['    printf("S %d\\n", sum);', "    return 0;", "}"]
        return "\n".join(lines) + "\n"


def show(expression, kind="long long"):
    """A statement that prints an observation of the pair."""
    form = {"long long": "%lld", "unsigned long": "%lu", "double": "%.17g", "string": "%s"}[kind]
    cast = "" if kind == "string" else "(%s)" % kind
    return 'printf("P %s\\n", %s(%s));' % (form, cast, expression)
