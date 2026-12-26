import re,sys
s=open(sys.argv[1]+'/Preview/src/Main.java').read();env={};out=[]
for m in re.finditer(r'static final int\s+([^;\[\]]+);',s):
    for part in re.split(r',(?![^(]*\))',m.group(1)):
        if '=' not in part: continue
        k,v=part.split('=',1);k=k.strip();v=v.strip()
        try: env[k]=eval(v,{},env)
        except Exception: continue
        out.append(f'#define tw_neondrive_Main_{k} {env[k]}L')
open(sys.argv[2],'w').write('#pragma once\n'+'\n'.join(out)+'\n')
