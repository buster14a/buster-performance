import sys, collections
KN = {1:'id',2:'int',3:'str',4:'chr',5:'i64',6:'flt',16:'(',17:')',18:'{',19:'}',20:'[',21:']',22:';',23:',',24:':',25:'?',26:'.',27:'->',28:'~',32:'=',33:'+=',34:'-=',35:'*=',36:'/=',37:'%=',38:'&=',39:'|=',40:'^=',41:'<<=',42:'>>=',43:'||',44:'&&',45:'|',46:'^',47:'&',48:'==',49:'!=',50:'<',51:'<=',52:'>',53:'>=',54:'<<',55:'>>',56:'+',57:'-',58:'*',59:'/',60:'%',61:'!',62:'--',63:'++',82:'return',83:'if',84:'else',85:'while',86:'for',87:'do',88:'break',89:'continue',90:'switch',91:'case',92:'default',93:'sizeof',94:'goto'}
lines = open(sys.argv[1]).read().split('\n')
units = []
i = 0
while i + 2 < len(lines):
    h = lines[i].split(' ', 6)
    if len(h) == 7 and lines[i + 1].startswith(' T') and lines[i + 2].startswith(' M'):
        toks = lines[i + 1][3:].split()
        kinds = tuple(int(t.split(':')[0]) for t in toks)
        units.append((h[0], int(h[1]), kinds, h[6]))
        i += 3
    else:
        i += 1
tot = sum(u[1] for u in units)
cyc = collections.Counter(); cnt = collections.Counter(); ex = {}
for cls, c, kinds, s in units:
    cyc[kinds] += c; cnt[kinds] += 1; ex.setdefault(kinds, s)
print("units %d, distinct kind sequences %d, total %.2fM" % (len(units), len(cyc), tot / 1e6))
acc = 0
N = int(sys.argv[2]) if len(sys.argv) > 2 else 60
for n, (k, c) in enumerate(cyc.most_common(N)):
    acc += c
    print("%3d %6.3fM %5.2f%% cum %5.1f%% x%-5d %-44s %s" % (n + 1, c / 1e6, 100 * c / tot, 100 * acc / tot, cnt[k], ' '.join(KN.get(x, str(x)) for x in k)[:44], ex[k]))
for N2 in (16, 32, 64, 128, 256, 512, 1024, 4096):
    print("top %4d kind sequences cover %.1f%% of cycles, %.1f%% of units" % (N2, 100 * sum(c for _, c in cyc.most_common(N2)) / tot, 100 * sum(cnt[k] for k, _ in cyc.most_common(N2)) / len(units)))
