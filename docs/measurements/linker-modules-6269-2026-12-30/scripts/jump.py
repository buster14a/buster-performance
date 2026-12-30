import json,subprocess,sys,time,os,threading
root=os.getcwd(); f,word=sys.argv[1:3]; wait=float(sys.argv[3])
p=subprocess.Popen(['clangd','--compile-commands-dir=build','--background-index','--log=verbose']+sys.argv[4:],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=open('/tmp/claude-0/s/807251852245/scratchpad/m4a/lsp.err','w'))
def send(m): b=json.dumps(m).encode(); p.stdin.write(b'Content-Length: %d\r\n\r\n'%len(b)+b); p.stdin.flush()
def read():
    n=0
    while True:
        l=p.stdout.readline().strip()
        if not l: break
        if l.lower().startswith(b'content-length'): n=int(l.split(b':')[1])
    return json.loads(p.stdout.read(n))
def ask(i,m,params):
    send({'jsonrpc':'2.0','id':i,'method':m,'params':params})
    while True:
        r=read()
        if r.get('id')==i and 'method' not in r: return r.get('result')
ask(1,'initialize',{'processId':None,'rootUri':'file://'+root,'capabilities':{}})
send({'jsonrpc':'2.0','method':'initialized','params':{}})
t=open(f).read(); uri='file://'+root+'/'+f
send({'jsonrpc':'2.0','method':'textDocument/didOpen','params':{'textDocument':{'uri':uri,'languageId':'c','version':1,'text':t}}})
time.sleep(wait)
i=t.index(word+'('); line=t.count('\n',0,i); col=i-(t.rfind('\n',0,i)+1)
r=ask(2,'textDocument/definition',{'textDocument':{'uri':uri},'position':{'line':line,'character':col}})
print('definition',[(x['uri'].split('/src/')[-1],x['range']['start']['line']+1) for x in r or []])
r=ask(3,'workspace/symbol',{'query':word}); print('symbols',[(x['name'],x['location']['uri'].split('/src/')[-1],x['location']['range']['start']['line']+1) for x in (r or [])][:6])
p.kill()
