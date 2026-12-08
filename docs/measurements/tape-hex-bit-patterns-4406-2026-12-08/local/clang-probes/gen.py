cases = {
 'hex_char': 'signed char c = 0xe2;', 'dec_char': 'signed char c = 226;', 'oct_char': 'signed char c = 0342;',
 'bin_char': 'signed char c = 0b11100010;', 'paren': 'signed char c = (0xe2);', 'plus0': 'signed char c = 0xe2 + 0;',
 'cast': 'signed char c = (int)0xe2;', 'neg': 'signed char c = -0x80;', 'neg_big': 'signed char c = -0x81;',
 'wide': 'signed char c = 0x1e2;', 'short_hex': 'short s = 0x8000;', 'short_dec': 'short s = 32768;',
 'short_ff': 'short s = 0xffff;', 'short_oct': 'short s = 0177777;', 'long_char': 'signed char c = 0xe2L;',
 'int_long': 'int i = 0x80000000L;', 'uint_hex': 'int i = 0x80000000;', 'comma': 'signed char c = (g(), 0xe2);',
 'comma_left': 'signed char c = (0xe2, g());', 'ternary': 'signed char c = g() ? 0xe2 : 1;',
 'arg': 'void f(signed char); void h(void){ f(0xe2); }', 'arg_dec': 'void f(signed char); void h(void){ f(226); }',
 'arg8': 'void f(int,int,int,int,int,int,int,signed char); void h(void){ f(0,0,0,0,0,0,0,0xe2); }',
 'ret': 'signed char r(void){ return 0x90; }', 'assign': 'signed char c; void h(void){ c = 0x90; }',
 'compound': 'short s; void h(void){ s += 0xffff; }', 'table': 'signed char t[] = { 1, 0xe2, 0x90 };',
 'table_dec': 'signed char t[] = { 1, 226 };', 'struct': 'struct S { signed char a; short b; } s = { 0xe2, 0x8000 };',
 'struct_dec': 'struct S { signed char a; } s = { 200 };', 'bitfield': 'struct B { int a : 8; } b = { 0xe2 };',
 'macro_obj': '#define X 0xe2\nsigned char c = X;', 'macro_fn': '#define F(x) x\nsigned char c = F(0xe2);',
 'macro_expr': '#define X (0xe2 + 0)\nsigned char c = X;', 'macro_dec': '#define X 226\nsigned char c = X;',
 'long_table': 'signed char t[] = { ' + ', '.join('0x%02x' % (0x80 + i) for i in range(40)) + ' };',
 'long_table_dec': 'signed char t[] = { ' + ', '.join('%d' % (0x80 + i) for i in range(40)) + ' };',
 'case': 'int k(signed char c){ switch (c) { case 0xe2: return 1; } return 0; }',
 'cmp': 'int k(signed char c){ return c == 0xe2; }', 'shift': 'signed char c = 0x71 << 1;',
 'char_lit': "signed char c = '\\xe2';", 'array_size': 'char a[0x80]; signed char c = sizeof a;',
 'enum': 'enum { E = 0xe2 }; signed char c = E;', 'u8': 'unsigned char u = 0xe2; signed char c = 0xff;',
}
import os
for n, body in cases.items():
    pre = 'int g(void);\n'
    open(n + '.c', 'w').write(pre + body + '\n')
