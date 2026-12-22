import re,sys
R=sys.argv[1]
print('| corpus | set 1 main ms | head ms | head/main | main copies spread | set 2 main ms | head ms | head/main | main copies spread |\n| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for c in 'lua33 musl1336 ctest220 sqlite3 raddbg radbin lnk hello'.split():
    row=[c]
    for s in '12':
        t=open(f'{R}/out/{c}-s{s}.txt').read()
        m=re.search(r'^  main +after itself mean= *([\d.]+)',t,re.M)[1]; h=re.search(r'^  head +after itself mean= *([\d.]+) ms.*?to main: after itself ([\d.]+)',t,re.M)
        row+=[m,h[1],h[2],re.search(r"copies spread ([\d.]+%)",t)[1]]
    print('| '+' | '.join(row)+' |')
