# relocs.py N ga|gp: a unit with N relocations in front of one that is read through a `const` object. main prints NULL for gp and N = 63, 127, 191, 255
import sys
n=int(sys.argv[1]); v=sys.argv[2]
print('int printf(const char*, ...); static const char ga[] = "array"; static const char* const gp = ga;')
print('int main(void) {'); print('\n'.join('static const char* const s%d = "s%d";'%(i,i) for i in range(n)))
print('const char* const p = %s; static const char* k = p; return printf("%%s ", k ? k : "NULL"), 0; }'%v)
