import re
def sub(f,pairs):
    s=open(f,encoding='utf-8',newline='').read();crlf='\r\n' in s;s=s.replace('\r\n','\n')
    for a,b in pairs:
        assert s.count(a)==1,(f,s.count(a),a[:70]);s=s.replace(a,b)
    open(f,'w',encoding='utf-8',newline='').write(s.replace('\n','\r\n') if crlf else s)
