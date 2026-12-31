import subprocess,difflib
for p in subprocess.check_output(['git','diff','--name-only'],text=True).split():
    if b'\0' in open(p,'rb').read(8000):continue
    old=subprocess.check_output(['git','show','HEAD:'+p]).splitlines(True);new=open(p,'rb').read().splitlines(True)
    k=lambda l:l.rstrip(b'\r\n');out=[];end=b'\r\n' if old and old[0].endswith(b'\r\n') else b'\n'
    for t,a,b,c,d in difflib.SequenceMatcher(None,[*map(k,old)],[*map(k,new)],autojunk=False).get_opcodes():
        if t=='equal':
            out+=old[a:b]
            if old[b-1].endswith(b'\n'):end=b'\r\n' if old[b-1].endswith(b'\r\n') else b'\n'
        else: out+=[k(l)+end for l in new[c:d]]
    open(p,'wb').write(b''.join(out))
