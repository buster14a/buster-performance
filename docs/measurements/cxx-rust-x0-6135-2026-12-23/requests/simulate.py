"""Runs the design's order of work over a fact graph. usage: simulate.py UNIT FACTS NM [cycles|missing|rules|table]

The driver asks for the unit's declarations in source order, then for the bodies that the object needs, then for every other
body (the default check). With --unchecked it starts from the object's bodies alone and declarations are asked for by name. A
fact that is asked for and not done is done at once, while the asker pauses. clang's order is not used.
"""
import collections
import re
import subprocess
import sys

KIND = {'T': 'declarations', 'C': 'classes', 'B': 'bodies', 'V': 'constants', 'S': 'substitutions', 'K': 'constraints', 'O': 'vtables and types',
        'L': 'lambdas'}


class Graph:
    def __init__(self, path):
        self.kind, self.tokens, self.name, self.made = {}, {}, {}, {}
        self.needs = collections.defaultdict(list)
        self.symbol = {}
        self.uses = collections.defaultdict(list)
        self.declared, self.bodies, self.roots, self.unknown = [], [], [], []
        for line in open(path, errors='replace'):
            f = line.rstrip('\n').split(' ')
            if f[0] == 'N':
                i = int(f[1])
                self.kind[i], self.tokens[i], self.made[i], self.name[i] = f[2], int(f[3]), f[5] == '1', ' '.join(f[6:])
            elif f[0] == 'E':
                self.needs[int(f[1])].append((int(f[2]), ' '.join(f[3:])))
            elif f[0] == 'M':
                self.symbol[int(f[1])] = f[2]
            elif f[0] == 'U':
                self.uses[int(f[1])].append(int(f[2]))
            elif f[0] == 'D':
                self.declared.append((int(f[1]), int(f[2]), ' '.join(f[3:])))
            elif f[0] == 'P':
                self.bodies.append(int(f[1]))
            elif f[0] == 'R':
                self.roots.append(int(f[1]))
            elif f[0] == 'X':
                self.unknown.append((int(f[1]), ' '.join(f[2:])))


class Run:
    def __init__(self, graph):
        self.g = graph
        self.state = {}
        self.pauses = collections.Counter()
        self.requests = collections.Counter()
        self.cycles = collections.Counter()
        self.cycle_example = {}
        self.runs = collections.Counter()
        self.deepest = 0
        self.nested = 0

    def ask(self, first):
        """One request by the driver: everything under it is done when this returns."""
        g = self.g
        if self.state.get(first) == 2:
            return
        self.state[first] = 1
        self.runs[first] += 1
        stack = [(first, iter(g.needs.get(first, ())))]
        while stack:
            at, needs = stack[-1]
            for to, rule in needs:
                self.requests[rule] += 1
                state = self.state.get(to, 0)
                if state == 1:
                    key = (g.kind[at], g.kind[to], rule)
                    self.cycles[key] += 1
                    self.cycle_example.setdefault(key, (at, to))
                elif state == 0:
                    self.pauses[g.kind[to]] += 1
                    self.state[to] = 1
                    self.runs[to] += 1
                    stack.append((to, iter(g.needs.get(to, ()))))
                    self.deepest = max(self.deepest, len(stack) - 1)
                    break
            else:
                self.state[at] = 2
                stack.pop()

    def done(self, kind):
        return [i for i, s in self.state.items() if s == 2 and self.g.kind[i] == kind]


def needed(g, run, roots, templates_only=False):
    """The bodies that code reaches from these, each asked for as it is reached."""
    seen = set()
    todo = collections.deque(roots)
    while todo:
        i = todo.popleft()
        if i in seen:
            continue
        seen.add(i)
        run.ask(i)
        for to in g.uses.get(i, ()):
            if to not in seen and (not templates_only or g.made.get(to) or g.kind[to] == 'O'):
                todo.append(to)
    return seen


def read_names(symbols):
    """What each symbol names. A constructor's and a destructor's variants have one name."""
    symbols = sorted(symbols)
    out = subprocess.run(['llvm-cxxfilt-23'], input='\n'.join(symbols) + '\n', capture_output=True, text=True, check=True).stdout.split('\n')
    # clang's object numbers the lambdas of a function that isn't inline by itself.
    return {s: re.sub(r"\$_\d+|'lambda\d*'(\([^()]*(\([^()]*\))*[^()]*\))?", 'lambda', o) for s, o in zip(symbols, out)}


OWN = re.compile(r'^(\.L|GCC_except_table|__cxx_global_var_init|_GLOBAL__|__clang_call_terminate|DW\.ref\.|\.text|\.data|\.bss|\.rodata|\.eh_frame|\.init_array|\.gcc|\.note|\.comment|\.llvm|\.strtab|\.rela|\.group|\.symtab|\.tbss|\.tdata|__tls_|__dso_handle|\.$)')
RUNTIME = re.compile(r'^(__cxa_|__dynamic_cast$|__u?(div|mod)ti3$|frexp[fl]?$|_Unwind_|__gxx_personality|_ZSt9terminatev|_GLOBAL_OFFSET_TABLE_|mem(cpy|set|move|cmp|chr)$|str(len|cmp|chr)$|bcmp$|_Zn[wa]m|_Zd[la]Pv|__dso_handle|_ZTVN10__cxxabiv1|__tls_get_addr)')


def main():
    unit, facts, nm = sys.argv[1:4]
    show = sys.argv[4] if len(sys.argv) > 4 else ''
    g = Graph(facts)
    checked = Run(g)
    for _, i, rule in sorted(g.declared, key=lambda d: d[0]):
        checked.requests[rule] += 1
        checked.ask(i)
    declared_facts = len(checked.state)
    declared_pauses = sum(checked.pauses.values())
    object_set = needed(g, checked, g.roots)
    object_pauses = sum(checked.pauses.values()) - declared_pauses
    needed(g, checked, sorted(set(g.bodies)), templates_only=True)

    unchecked = Run(g)
    unchecked_set = needed(g, unchecked, g.roots)
    assert unchecked_set == object_set

    for name, run in (('checked', checked), ('unchecked', unchecked)):
        kinds = {k: run.done(k) for k in KIND}
        twice = sum(1 for n in run.runs.values() if n > 1)
        tokens = sum(g.tokens[i] for i in kinds['B'])
        made = sum(1 for i in kinds['C'] if g.made[i])
        print(f'{unit}\t{name}\t' + '\t'.join(str(len(kinds[k])) for k in KIND) + f'\t{made}\t{sum(1 for i in kinds["B"] if g.made[i])}\t{tokens}\t{sum(run.requests.values())}\t{sum(run.pauses.values())}\t'
              f'{run.deepest}\t{sum(run.cycles.values())}\t{twice}\t' + '\t'.join(str(run.pauses[k]) for k in 'TCBVSK'))

    # Two facts for one body would be a body worked out twice.
    by_symbol = collections.defaultdict(list)
    for i, s in g.symbol.items():
        by_symbol[s].append(i)
    double = {s: v for s, v in by_symbol.items() if len(v) > 1}

    defined, undefined = set(), set()
    for line in open(nm):
        f = line.split()
        if len(f) >= 2 and not OWN.match(f[-1]) and f[-2] not in 'Nna':
            (undefined if f[-2] == 'U' else defined).add(f[-1])
    have = {g.symbol[i] for i in object_set if i in g.symbol}
    told = read_names(have | defined | undefined)
    names = {told[s] for s in have}

    def known(symbol):
        name = told[symbol]
        for start, of in (('typeinfo name for ', 'typeinfo for '), ('VTT for ', 'vtable for '), ('guard variable for ', '')):
            if name.startswith(start):
                name = of + name[len(start):]
        construction = re.match(r'construction vtable for (.*)-in-(.*)', name)
        if construction:
            name = 'vtable for ' + construction.group(2)
        name = re.sub(r'^(non-virtual thunk to|virtual thunk to|covariant return thunk to) ', '', name)
        return name in names

    missing = sorted(s for s in defined if not known(s))
    missing_references = sorted(s for s in undefined if not known(s) and not RUNTIME.match(s))
    print(f'{unit}\temission\tdefined={len(defined)}\tnot_settled={len(missing)}\treferences={len(undefined)}\tnot_settled={len(missing_references)}\tbodies_twice={len(double)}\tdeclaration_pauses={declared_pauses}'
          f'\tobject_pauses={object_pauses}\tunknown={sum(n for n, _ in g.unknown)}')
    if show == 'table':
        for (a, b, rule), n in checked.cycles.most_common():
            x, y = checked.cycle_example[a, b, rule]
            print(f'cycle\t{unit}\t{n}\t{KIND[a]}\t{KIND[b]}\t{rule}\t{g.name[x]}\t{g.name[y]}')
        for rule, n in checked.requests.most_common():
            print(f'rule\t{unit}\t{n}\t{rule}')
    if show == 'cycles':
        for (a, b, rule), n in checked.cycles.most_common():
            x, y = checked.cycle_example[a, b, rule]
            print(f'  {n:6} {KIND[a]} -> {KIND[b]}: {rule}  ({g.name[x]} {x} -> {g.name[y]} {y})')
    if show == 'missing':
        for s in missing + ['--'] + missing_references:
            print('  ' + s)
        for s, v in list(double.items())[:20]:
            print('  twice', s, [(i, g.kind[i]) for i in v])
        for n, what in g.unknown:
            print('  unknown', n, what)
    if show == 'rules':
        for rule, n in checked.requests.most_common():
            print(f'  {n:7} {rule}')


main()
