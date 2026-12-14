from pathlib import Path
with Path('switch4096.c').open('w') as f:
    f.write('enum token {\n')
    for i in range(4096):
        f.write(f'T{i},\n')
    f.write('};\nint decode(enum token t) {\nswitch (t) {\n')
    for i in range(4096):
        n = i * 157 % 4096
        f.write(f'case T{n}: return {n ^ 19};\n')
    f.write('}\nreturn -1;\n}\n')
