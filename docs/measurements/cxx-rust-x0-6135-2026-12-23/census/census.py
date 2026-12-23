"""Counts of what C++ units contain, from clang's own output. usage: census.py KIND NAME < clang output

KIND     input                                                  prints
tokens   clang++ -E -P                                          tokens by where they are written
bodies   -O0 -gline-tables-only -S -emit-llvm [-femit-all-decls] function tokens read, by instantiation
trace    -ftime-trace=/dev/stdout -ftime-trace-granularity=0    semantic work, how it nests, what comes early
names    -Xclang -ast-dump, declarations and expressions only   what a template's definition settles
debug    -O0 -g -fstandalone-debug -S -emit-llvm                classes that the emitted code reaches
"""
import collections
import json
import re
import sys

TOKEN = re.compile(r'''R"([^( ]*)\(.*?\)\1"|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[A-Za-z_$][\w$]*|\.?\d(?:[eEpP][+-]|[\w.'])*'''
                   r'''|<<=|>>=|<=>|\.\.\.|->\*|::|->|\+\+|--|&&|\|\||[-+*/%&|^=!<>]=|<<|\.\*|##|\S''', re.S)


def strip_template_header(head):
    """The declaration after its template<...> headers, and whether any of them has parameters."""
    templated = False
    while head and head[0] == 'template':
        if len(head) > 1 and head[1] != '<':
            return head, False  # an explicit instantiation
        depth = 0
        at = 1
        for at, token in enumerate(head[1:], 1):
            depth += {'<': 1, '>': -1, '>>': -2}.get(token, 0)
            if depth <= 0 and at > 1:
                break
        templated = templated or at > 2
        head = head[at + 1:]
        if head and head[0] == 'requires':
            return head, True
    return head, templated


def tokens(name, text):
    scopes = []
    head = []
    inside = collections.Counter()
    declarations = collections.Counter()
    for match in TOKEN.finditer(text):
        token = match.group(0)
        scope = scopes[-1] if scopes else ('ns', False)
        inside[scope] += 1
        if token == '{':
            if scope[0] in ('fn', 'init'):
                scopes.append(scope)
            else:
                body, templated = strip_template_header(head)
                templated = templated or scope[1]
                kind = 'fn'
                if 'namespace' in body[:2] or (body[:1] == ['extern'] and len(body) == 2):
                    kind = 'ns'
                elif 'enum' in body[:2]:
                    kind = 'enum'
                elif any(t in ('class', 'struct', 'union') for t in body[:3]) and not ('(' in body and body[-1] == ')' and ':' not in body):
                    kind = 'class'
                elif '=' in body and ('(' not in body or body.index('=') < body.index('(')):
                    kind = 'init'
                if kind in ('fn', 'class', 'enum') and scope[0] in ('ns', 'class'):
                    declarations[scope[0]] += 1
                scopes.append((kind, templated))
            head = []
        elif token == '}':
            if scopes:
                scopes.pop()
            head = []
        elif token == ';':
            if head and scope[0] in ('ns', 'class'):
                declarations[scope[0]] += 1
            head = []
        elif token == ':' and head and head[-1] in ('public', 'private', 'protected'):
            head = []
        else:
            head.append(token)
    total = sum(inside.values())
    plain = inside[('fn', False)]
    templates = inside[('fn', True)]
    print(f'{name}\ttokens={total}\tdeclarations={total - plain - templates}\tplain_bodies={plain}\ttemplate_bodies={templates}'
          f'\tnamespace_declarations={declarations["ns"]}\tclass_members={declarations["class"]}')


def subprograms(ir):
    files = {}
    for m in re.finditer(r'^!(\d+) = !DIFile\(filename: "([^"]*)", directory: "([^"]*)"', ir, re.M):
        files[m.group(1)] = m.group(2) if m.group(2).startswith('/') else m.group(3) + '/' + m.group(2)
    first = {}
    for m in re.finditer(r'^!(\d+) = distinct !DISubprogram\((.*)\)$', ir, re.M):
        where = re.search(r'file: !(\d+)', m.group(2))
        line = re.search(r'\bline: (\d+)', m.group(2))
        if where and line:
            first[m.group(1)] = (files.get(where.group(1), ''), int(line.group(1)))
    parent = {m.group(1): m.group(2) for m in re.finditer(r'^!(\d+) = (?:distinct )?!DILexicalBlock(?:File)?\(scope: !(\d+)', ir, re.M)}
    last = {k: v[1] for k, v in first.items()}
    for m in re.finditer(r'^!\d+ = (?:distinct )?!DILocation\(line: (\d+),(?: column: \d+,)? scope: !(\d+)', ir, re.M):
        scope = m.group(2)
        while scope in parent:
            scope = parent[scope]
        if scope in last:
            last[scope] = max(last[scope], int(m.group(1)))
    return first, last, files


SOURCES = {}


def source_lines(path):
    if path not in SOURCES:
        try:
            text = open(path, errors='replace').read()
        except OSError:
            text = ''
        text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
        SOURCES[path] = re.sub(r'//[^\n]*', '', text).split('\n')
    return SOURCES[path]


def bodies(name, ir):
    first, last, _ = subprograms(ir)
    prefix = {}
    count = collections.Counter()
    size = {}
    for key, (path, line) in first.items():
        if path not in prefix:
            total = [0]
            for text in source_lines(path):
                total.append(total[-1] + (sum(1 for _ in TOKEN.finditer(text)) if text.strip() else 0))
            prefix[path] = total
        table = prefix[path]
        end = min(last[key] + 1, len(table) - 1)
        start = min(line - 1, end)
        count[(path, line)] += 1
        size[(path, line)] = max(size.get((path, line), 0), table[end] - table[start])
    read = sum(count[k] * size[k] for k in count)
    distinct = sum(size.values())
    print(f'{name}\tfunctions={sum(count.values())}\tsource_functions={len(count)}\ttokens_read={read}\tdistinct_tokens={distinct}'
          f'\ttimes_read={read / max(1, distinct):.2f}')


def without_arguments(name):
    kept = []
    depth = 0
    for letter in name:
        depth += {'<': 1, '>': -1}.get(letter, 0)
        if depth == 0 and letter != '>':
            kept.append(letter)
    return ''.join(kept)


def trace(name, text):
    events = [e for e in json.loads(text)['traceEvents'] if e.get('ph') == 'X']
    kinds = {'InstantiateClass': 'class', 'InstantiateFunction': 'function', 'EvaluateAsConstantExpr': 'constant',
             'EvaluateAsInitializer': 'constant', 'EvaluateAsRValue': 'constant'}
    late = [(e['ts'], e['ts'] + e['dur']) for e in events if e['name'] == 'PerformPendingInstantiations']
    total = collections.Counter()
    early = 0
    nested = 0
    counted = 0
    deepest = 0
    stack = []
    for e in sorted((e for e in events if e['name'] in kinds), key=lambda e: (e['ts'], -e['dur'])):
        while stack and stack[-1] <= e['ts']:
            stack.pop()
        kind = kinds[e['name']]
        total[kind] += 1
        early += kind == 'function' and not any(a <= e['ts'] < b for a, b in late)
        if kind != 'constant' or stack:
            counted += 1
            nested += bool(stack)
            deepest = max(deepest, len(stack))
        stack.append(e['ts'] + e['dur'])
    templates = {without_arguments(e.get('args', {}).get('detail', '')) for e in events if e['name'] == 'InstantiateClass'}
    checks = [e.get('args', {}).get('detail', '') for e in events if e['name'] == 'CheckConstraintSatisfaction']
    print(f'{name}\tclasses={total["class"]}\tclass_templates={len(templates)}\tfunctions={total["function"]}\tfunctions_before_the_end={early}\tnested={nested}\tof={counted}'
          f'\tdeepest={deepest}\tconstraint_checks={len(checks)}\tdistinct_checks={len(set(checks))}')


def names(name, stream):
    waiting = {'UnresolvedLookupExpr', 'UnresolvedMemberExpr', 'CXXDependentScopeMemberExpr', 'DependentScopeDeclRefExpr', 'CXXUnresolvedConstructExpr'}
    calls = {'CallExpr', 'CXXMemberCallExpr', 'CXXOperatorCallExpr', 'CXXConstructExpr', 'CXXTemporaryObjectExpr'}
    functions = {'FunctionDecl', 'CXXMethodDecl', 'CXXConstructorDecl', 'CXXDestructorDecl', 'CXXConversionDecl'}
    row = re.compile(r'^([ |`-]*)(\w+) 0x')
    count = collections.Counter()
    stack = []
    for line in stream:
        m = row.match(line)
        if not m:
            continue
        depth = len(m.group(1))
        kind = m.group(2)
        while stack and stack[-1][0] >= depth:
            stack.pop()
        state = stack[-1][2] if stack else 0  # 0 plain, 1 a template's definition, 2 an instance
        if kind == 'ClassTemplatePartialSpecializationDecl' or (kind == 'CXXRecordDecl' and stack and stack[-1][1] == 'ClassTemplateDecl'):
            state = 1
        elif kind == 'ClassTemplateSpecializationDecl':
            state = 2
        elif kind in functions and stack and stack[-1][1] == 'FunctionTemplateDecl':
            if state != 2:
                state = 2 if stack[-1][3] else 1
            stack[-1][3] = True
        stack.append([depth, kind, state, False])
        if state == 1:
            waits = '<dependent type>' in line
            if kind in waiting:
                count['waiting'] += 1
            elif kind in ('DeclRefExpr', 'MemberExpr'):
                count['settled'] += 1
            if kind in calls:
                count['calls_waiting' if waits else 'calls_settled'] += 1
            if kind.endswith(('Expr', 'Operator', 'Literal')):
                count['expressions'] += 1
                count['expressions_waiting'] += waits
    share = count['settled'] / max(1, count['settled'] + count['waiting'])
    print(f'{name}\tnames_settled={count["settled"]}\tnames_waiting={count["waiting"]}\tsettled_share={share:.2f}\texpressions={count["expressions"]}'
          f'\texpressions_waiting={count["expressions_waiting"]}\tcalls_settled={count["calls_settled"]}\tcalls_waiting={count["calls_waiting"]}')


def debug(name, ir):
    _, _, files = subprograms(ir)
    reached = 0
    definitions = set()
    for m in re.finditer(r'^!\d+ = (?:distinct )?!DICompositeType\(tag: DW_TAG_(?:class|structure|union)_type, (.*)\)$', ir, re.M):
        where = re.search(r'file: !(\d+)', m.group(1))
        line = re.search(r'\bline: (\d+)', m.group(1))
        if 'DIFlagFwdDecl' not in m.group(1) and where and line:
            reached += 1
            definitions.add((files.get(where.group(1), ''), int(line.group(1))))
    declared = 0
    for path, line in definitions:
        depth = 0
        body = None
        opened = False
        before = ''
        for text in source_lines(path)[line - 1:line + 4000]:
            if text.lstrip().startswith('#'):
                continue
            for m in TOKEN.finditer(text):
                token = m.group(0)
                declared += body is None
                if token == '{':
                    depth += 1
                    if opened and body is None and before in (')', 'const', 'noexcept', 'override', 'final', '}'):
                        body = depth
                    opened = True
                elif token == '}':
                    if body == depth:
                        body = None
                    depth -= 1
                elif token == ';' and not opened:
                    opened = True
                    depth = 0
                    break
                before = token
            if opened and depth <= 0:
                break
    print(f'{name}\tclasses_reached={reached}\tclass_definitions={len(definitions)}\tdeclaration_tokens={declared}')


if __name__ == '__main__':
    KIND, NAME = sys.argv[1:3]
    if KIND == 'names':
        names(NAME, sys.stdin)
    else:
        {'tokens': tokens, 'bodies': bodies, 'trace': trace, 'debug': debug}[KIND](NAME, sys.stdin.read())
