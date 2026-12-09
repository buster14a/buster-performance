# h3.py: operand_ident_lparen's next label loaded after the cold branch, not live across it.
import sys
p = sys.argv[1] + '/src/buster/compiler/c_tape_expr.c'
s = open(p).read()
a = """                operand_ident_lparen:
                {
                    const void* next = operand_labels[operand_nexts[pairs[pos + 2u]]];
                    tape_expr_push_ident(cc, data[pos], true);"""
assert s.count(a) == 1
s = s.replace(a, """                operand_ident_lparen:
                {
                    tape_expr_push_ident(cc, data[pos], true);""")
b = """                            pos = cc->pos;
                            next = operand_labels[operand_nexts[pairs[pos]]];
                            goto *next;"""
assert s.count(b) == 1
s = s.replace(b, """                            pos = cc->pos;
                            goto *operand_labels[operand_nexts[pairs[pos]]];""")
i = s.index("operand_ident_lparen:")
j = s.index("                    pos += 2;\n                    goto *next;\n", i)
s = s[:j] + "                    pos += 2;\n                    goto *operand_labels[operand_nexts[pairs[pos]]];\n" + s[j + len("                    pos += 2;\n                    goto *next;\n"):]
open(p, 'w').write(s)
