#!/usr/bin/env python3
"""Counts what buster's own C looks like, for the limits and rules of the Buster language (L0).

usage: census.py CHECKOUT > census.txt

It reads tokens, not types. Each figure that needs a type says so below and in README.md: it goes by names.
"""
import collections
import glob
import re
import subprocess
import sys

SETS = {
    "engine": ["src/buster/compiler/c_wavefront*.[ch]"],
    "linker": ["src/buster/compiler/" + p for p in ("foreign*.[ch]", "link*.[ch]", "import*.[ch]", "lane*.[ch]", "executable*.[ch]", "inflate*.[ch]", "zstd*.[ch]")],
    "tools": ["tools/ci/*.[ch]", "tools/wavefront/*.[ch]", "tools/performance/*.[ch]", "tools/dco/*.[ch]"],
}
KEYWORDS = set("""auto break case char const continue default do double else enum extern float for goto if inline int long register
restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool _Alignas _Alignof
_Static_assert __attribute__ bool _Generic __typeof__ typeof __asm__ asm""".split())
TYPE_WORDS = set("char const double enum float int long short signed struct union unsigned void volatile _Bool bool static register extern auto".split())
CONTROL = ("if", "for", "while", "switch", "else", "do")
TOKEN = re.compile(r'''(?P<comment>//[^\n]*|/\*.*?\*/)|(?P<directive>(?<![^\n])[ \t]*\#(?:[^\n\\]|\\.|\\\n)*)|(?P<string>"(?:\\.|[^"\\\n])*")
|(?P<char>'(?:\\.|[^'\\\n])*')|(?P<number>\.?\d(?:[eEpP][+-]|[\w.])*)|(?P<name>[A-Za-z_]\w*)
|(?P<mark><<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[{}()\[\];,.:?~!<>=+\-*/%&|^])|(?P<line>\n)''', re.S | re.X)


class File:
    def __init__(self, path):
        text = open(path, errors="replace").read()
        self.size = len(text)
        self.comment = 0
        self.text, self.kind, self.line = [], [], []
        self.strings = self.strings_slash = self.strings_quote = self.conditions = 0
        line = 0
        for match in TOKEN.finditer(text):
            kind, value = match.lastgroup, match.group()
            if kind == "comment":
                self.comment += len(value)
            elif kind == "directive":
                self.conditions += bool(re.match(r"\s*#\s*(if|ifdef|ifndef)\b", value))
            elif kind != "line":
                if kind == "string":
                    self.strings += 1
                    self.strings_slash += " //" in value
                    self.strings_quote += '\\"' in value
                self.text.append(value)
                self.kind.append(kind)
                self.line.append(line)
            line += value.count("\n")
        self.macros = set(re.findall(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)\(", text, re.M))
        self.partner = [-1] * len(self.text)
        stack = []
        for i, value in enumerate(self.text):
            if self.kind[i] == "mark":
                if value in "([{":
                    stack.append(i)
                elif value in ")]}" and stack:
                    j = stack.pop()
                    self.partner[i], self.partner[j] = j, i


def percent(part, whole):
    return 100.0 * part / whole if whole else 0.0


def top_level(file, fields, changing):
    """Struct fields (name of the struct, names, whether it is a pointer, the other names) and globals without `const`."""
    text, kind, partner = file.text, file.kind, file.partner
    i = start = 0
    while i < len(text):
        if kind[i] == "mark" and text[i] == "{":
            if partner[i] < 0:
                break
            head = text[start:i]
            if i and text[i - 1] not in (")", "=") and ("struct" in head or "union" in head):
                names = [v for v, k in zip(head, kind[start:i]) if k == "name" and v not in KEYWORDS]
                owner = names[-1] if names else "?%s:%d" % (id(file), i)
                begin = p = i + 1
                while p < partner[i]:
                    if text[p] == ";" and kind[p] == "mark":
                        part, kinds = text[begin:p], kind[begin:p]
                        words = [v for v, k in zip(part, kinds) if k == "name" and v not in KEYWORDS]
                        if words:
                            cut = min([part.index(c) for c in ("[", ":") if c in part] or [len(part)])
                            before = [v for v, k in zip(part[:cut], kinds) if k == "name" and v not in KEYWORDS]
                            declared = words[1:] if "," in part and cut == len(part) else before[-1:]
                            fields.append((owner, declared, "*" in part, [w for w in words if w not in declared]))
                        begin = p + 1
                    elif text[p] in "{(" and kind[p] == "mark" and partner[p] > 0:
                        p = partner[p]
                    p += 1
            i = partner[i] + 1
            if i < len(text) and text[i] == ";":
                i += 1
            start = i
            continue
        if text[i] == ";" and kind[i] == "mark":
            part = text[start:i]
            if part and "typedef" not in part and "(" not in part and "const" not in part and part[0] not in ("struct", "enum"):
                cut = min([part.index(c) for c in ("=", "[") if c in part] or [len(part)])
                words = [v for v in part[:cut] if re.match(r"[A-Za-z_]", v) and v not in KEYWORDS]
                changing.update(words[-1:])
            start = i + 1
        i += 1


class Function:
    pass


def functions(file):
    text, kind, partner, line = file.text, file.kind, file.partner, file.line
    i = 0
    while i < len(text):
        if not (kind[i] == "mark" and text[i] == "{"):
            i += 1
            continue
        end = partner[i]
        if end < 0:
            return
        opening = partner[i - 1] if i and text[i - 1] == ")" else -1
        if opening > 0 and kind[opening - 1] == "name":
            f = Function()
            f.name, f.statements, f.lines, f.calls, f.depths = text[opening - 1], [], [], [], []
            f.names, f.members, f.literals, f.called = set(), set(), set(), set()
            f.why, f.arguments, f.chains, f.long = set(), [], collections.Counter(), collections.Counter()
            f.closers, f.tables, f.tables_fit = 0, 0, 0
            declared = collections.defaultdict(set)
            chain, inside = {}, []
            f.choices = f.gotos = 0
            depth = deepest = calls = 0
            p = start = i + 1
            while p < end:
                v, k = text[p], kind[p]
                ends = False
                if k == "name":
                    f.gotos += v == "goto"
                    if v in ("goto", "union", "asm", "__asm__"):
                        f.why.add("goto, union or asm")
                    if v not in KEYWORDS:
                        f.long[(len(v) > 16) + (len(v) > 32) + (len(v) > 63)] += 1
                        called = text[p + 1] == "("
                        if v.startswith(("_mm", "__m", "_k", "_cvt")):
                            f.why.add("vector code")
                        if text[p - 1] in (".", "->"):
                            f.members.add(v)
                            if text[p - 2] not in ("{", ","):
                                q = p - 2
                                while text[q] == "]" and partner[q] > 0:
                                    q = partner[q] - 1
                                chain[p] = chain.get(q, 0) + 1
                                f.chains[chain[p]] += 1
                                if called:
                                    f.why.add("function pointer")
                        elif called:
                            f.called.add(v)
                            calls += 1
                            count, q = 0, p + 2
                            if partner[p + 1] > p + 2:
                                count = 1
                                while q < partner[p + 1]:
                                    if kind[q] == "mark" and text[q] in "([{" and partner[q] > 0:
                                        q = partner[q]
                                    count += text[q] == "," and kind[q] == "mark"
                                    q += 1
                            f.arguments.append(count)
                        else:
                            f.names.add(v)
                elif k in ("number", "char"):
                    f.literals.add(v)
                elif k == "mark":
                    close = partner[p]
                    if v == "(" and close > 0 and text[close - 1] == "*" and close - p < 7 and text[p - 1] != "sizeof" and all(kind[x] == "name" or text[x] == "*" for x in range(p + 1, close)):
                        f.why.add("pointer cast")
                    f.choices += v == "?"
                    if v in "([":
                        depth += 1
                    elif v in ")]":
                        depth -= 1
                    elif v == "{":
                        if depth > 0 or text[p - 1] in ("=", ",", "(", "return") or (text[p - 1] == ")" and text[start] not in CONTROL):
                            depth += 1
                            inside.append(close)
                        else:
                            ends = True
                    elif v == "}":
                        if inside and inside[-1] == p:
                            inside.pop()
                            depth -= 1
                        else:
                            ends = True
                    elif depth == 0 and (v == ";" or (v == ":" and text[start] in ("case", "default"))):
                        ends = True
                    deepest = max(deepest, depth)
                if ends:
                    if p > start:
                        f.calls.append(calls)
                        f.lines.append(line[p] - line[start] + 1)
                        f.depths.append(deepest)
                        q, words = start, []
                        while q < p and text[q] in TYPE_WORDS:
                            words.append(text[q])
                            q += 1
                        if (not words or words[-1] in ("struct", "enum", "union", "const", "static")) and kind[q] == "name" and text[q] not in KEYWORDS:
                            words.append(text[q])
                            q += 1
                        while q < p and text[q] in ("*", "const", "restrict"):
                            words.append(text[q])
                            q += 1
                        if kind[start] == "name" and words and kind[q] == "name" and text[q] not in KEYWORDS and text[q + 1] in ("=", ";", "[", ","):
                            declared[text[q]].add(" ".join(w for w in words if w not in ("const", "static")))
                    f.statements.append(p + 1 - start)
                    f.closers += p == start and v == "}"
                    if p + 1 - start > 64:
                        # `= {` outside brackets: the declaration of a table
                        q = start
                        while q < p and not (text[q] == "=" and text[q + 1] == "{"):
                            q = partner[q] + 1 if text[q] in "([{" and kind[q] == "mark" and partner[q] > 0 else q + 1
                        if q < p:
                            size, inner = elements_fit(text, kind, partner, start, p + 1)
                            f.tables += 1
                            f.tables_fit += inner and size <= 64
                    start, deepest, calls = p + 1, 0, 0
                p += 1
            f.tokens = sum(f.statements)
            f.other_type = sum(len(t) > 1 for t in declared.values())
            f.accessed = {text[p] for p in chain}
            yield f
        i = end + 1


def elements_fit(text, kind, partner, begin, end, limit=64):
    """Tokens from begin to end with each braced list counted as one, and whether every element in the lists fits."""
    count, fits, i = 0, True, begin
    while i < end:
        if text[i] == "{" and kind[i] == "mark" and partner[i] > 0:
            first, j, close = i + 1, i + 1, partner[i]
            while j <= close:
                if j == close or (text[j] == "," and kind[j] == "mark"):
                    size, inner = elements_fit(text, kind, partner, first, j, limit)
                    fits = fits and inner and size <= limit
                    first = j + 1
                elif text[j] in "([{" and kind[j] == "mark" and partner[j] > 0:
                    j = partner[j]
                j += 1
            i = close
        count += 1
        i += 1
    return count, fits


def windows(statements, limit=64):
    """Whole statements of one function, packed into windows of `limit` tokens."""
    count = filled = used = 0
    for size in statements:
        if size <= limit:
            if filled + size > limit:
                count += 1
                filled = 0
            filled += size
            used += size
    return count + (filled > 0), used


def report(name, files):
    fields, changing, macros = [], set(), set()
    for file in files:
        top_level(file, fields, changing)
        macros |= file.macros
    pointers = {"String8"}
    for _ in range(6):
        for owner, _names, star, types in fields:
            if star or any(t in pointers for t in types):
                pointers.add(owner)
    pointer_field = collections.defaultdict(bool)
    owners = collections.Counter()
    for owner, names, star, types in fields:
        for field in names:
            pointer_field[field] |= star or any(t in pointers for t in types)
            owners[bool(star or any(t in pointers for t in types))] += 1
    all_functions = [f for file in files for f in functions(file)]
    for f in all_functions:
        if any(pointer_field[m] for m in f.accessed):
            f.why.add("stored pointer")
        if f.names & changing:
            f.why.add("changing global")
    tokens = sum(f.tokens for f in all_functions)
    statements = [s for f in all_functions for s in f.statements]
    out = []

    def row(label, value):
        out.append((label, value))

    row("files", "%d" % len(files))
    row("lines", "%d" % sum(file.lines for file in files))
    row("tokens", "%d" % sum(len(file.text) for file in files))
    row("functions", "%d" % len(all_functions))
    row("body tokens", "%d" % tokens)
    closers = sum(f.closers for f in all_functions)
    row("statements, without lone closing braces", "%d" % (len(statements) - closers))
    over = [s for s in statements if s > 64]
    row("statements over 64 tokens", "%d = %.2f%%, with %.1f%% of the body tokens" % (len(over), percent(len(over), len(statements) - closers), percent(sum(over), tokens)))
    tables, tables_fit = sum(f.tables for f in all_functions), sum(f.tables_fit for f in all_functions)
    row("of those, tables of data; with every element within 64", "%d; %d" % (tables, tables_fit))
    row("statements over 64 tokens, such tables exempt", "%d = %.2f%%" % (len(over) - tables_fit, percent(len(over) - tables_fit, len(statements) - closers)))
    ordered = sorted(statements)
    row("tokens a statement: median, 90%, 99%", " ".join(str(ordered[int(len(ordered) * p)]) for p in (0.5, 0.9, 0.99)))
    row("statements over several lines", "%.1f%%" % percent(sum(l > 1 for f in all_functions for l in f.lines), sum(len(f.lines) for f in all_functions)))
    row("statements with more than one call", "%.1f%%" % percent(sum(c > 1 for f in all_functions for c in f.calls), sum(len(f.calls) for f in all_functions)))
    row("statements with brackets deeper than 4", "%.2f%%" % percent(sum(d > 4 for f in all_functions for d in f.depths), sum(len(f.depths) for f in all_functions)))
    packed = [windows(f.statements) for f in all_functions]
    row("64-token windows of whole statements, function by function", "%.1f%% full" % percent(sum(u for _, u in packed), 64 * sum(c for c, _ in packed)))
    for f in all_functions:
        f.bank = f.names | f.called
    for label, attribute in (("names, called functions included,", "bank"), ("fields", "members"), ("literals", "literals")):
        parts = []
        for limit in (64, 128, 256):
            big = [f for f in all_functions if len(getattr(f, attribute)) > limit]
            parts.append("over %d: %d functions, %.1f%% of tokens" % (limit, len(big), percent(sum(f.tokens for f in big), tokens)))
        row("different %s in a function" % label, "; ".join(parts))
    row("functions over 256 in any of the three", "%d" % sum(max(len(f.bank), len(f.members), len(f.literals)) > 256 for f in all_functions))
    row("functions over 256 in all three together", "%d" % sum(len(f.bank) + len(f.members) + len(f.literals) > 256 for f in all_functions))
    row("names declared again with another type", "%d in %d functions" % (sum(f.other_type for f in all_functions), sum(f.other_type > 0 for f in all_functions)))
    lengths = sum((f.long for f in all_functions), collections.Counter())
    total = sum(lengths.values())
    row("uses of names over 16, 32, 63 bytes", "%.1f%%, %.2f%%, %d" % (percent(total - lengths[0], total), percent(lengths[2] + lengths[3], total), lengths[3]))
    arguments = [a for f in all_functions for a in f.arguments]
    row("calls with more than 8 arguments", "%.1f%%" % percent(sum(a > 8 for a in arguments), len(arguments)))
    chains = sum((f.chains for f in all_functions), collections.Counter())
    row("field accesses one, two, more steps deep", "%.1f%%, %.1f%%, %.1f%%" % tuple(percent(c, sum(chains.values())) for c in (chains[1], chains[2], sum(chains.values()) - chains[1] - chains[2])))
    row("strings, with a blank and //, with an escaped quote", "%d, %d, %d" % (sum(f.strings for f in files), sum(f.strings_slash for f in files), sum(f.strings_quote for f in files)))
    row("?:, goto, #if", "%d, %d, %d" % (sum(f.choices for f in all_functions), sum(f.gotos for f in all_functions), sum(f.conditions for f in files)))
    joined = "\n".join(file.raw for file in files)
    row("declared function pointers, unions", "%d, %d" % (len(re.findall(r"\(\*[a-z_]+\)\(", joined)), len(re.findall(r"^\s*(?:typedef )?union\b", joined, re.M))))
    row("flags tested with &, set with |=", "%d, %d" % (len(re.findall(r"& *\(?(?:BUSTER|WF|FOREIGN|LINK)[A-Z0-9_]+", joined)), len(re.findall(r"\|= *\(?[A-Z][A-Z0-9_]+", joined))))
    row("arrays sized by the number of an enum", "%d" % len(re.findall(r"\[[A-Z][A-Z0-9_]*_(?:COUNT|LAST|MAX|NUM)[A-Z_]*(?: \+ 1)?\]", joined)))
    row("lines with AVX-512 intrinsics", "%d" % sum("_mm512_" in l or "_mm256_" in l or "_mm_" in l for l in joined.split("\n")))
    row("struct fields that hold a pointer (by names)", "%.1f%%" % percent(owners[True], sum(owners.values())))
    reasons = collections.Counter()
    for f in all_functions:
        for w in f.why:
            reasons[w] += f.tokens
    row("tokens in functions with (by names)", ", ".join("%s %.0f%%" % (w, percent(c, tokens)) for w, c in reasons.most_common()))
    table = collections.defaultdict(list)
    for f in all_functions:
        table[f.name].append(f)
    kept = {n for n, fs in table.items() if all(not f.why for f in fs)}
    row("functions with none of these", "%d, %d tokens" % (sum(len(table[n]) for n in kept), sum(f.tokens for n in kept for f in table[n])))
    while True:
        drop = {n for n in kept if any((c in table and c not in kept) or (c not in table and c not in macros and not c.startswith("__builtin")) for f in table[n] for c in f.called)}
        if not drop:
            break
        kept -= drop
    row("of those, calling only each other", "%d, %d tokens" % (sum(len(table[n]) for n in kept), sum(f.tokens for n in kept for f in table[n])))
    print("## " + name)
    for label, value in out:
        print("%-58s %s" % (label, value))
    print()


def main():
    root = sys.argv[1]
    print("buster at " + subprocess.run(["git", "-C", root, "rev-parse", "HEAD"], capture_output=True, text=True, check=True).stdout.strip())
    print()
    everything = []
    for name, patterns in SETS.items():
        files = []
        for path in sorted({p for pattern in patterns for p in glob.glob(root + "/" + pattern)}):
            file = File(path)
            file.raw = open(path, errors="replace").read()
            file.lines = file.raw.count("\n")
            files.append(file)
        report(name, files)
        everything += files
    report("all three", everything)


if __name__ == "__main__":
    main()
