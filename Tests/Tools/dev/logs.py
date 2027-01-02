#!/usr/bin/env python3
"""Adds phone logs to the one kept on the branch `logs`, without doubles, in order of time.
python3 -I Tests/Tools/dev/logs.py performance.csv new-log.txt ...
   git worktree add /tmp/logs-branch origin/logs   gives performance.csv"""
import csv,os,sys
out,*more=sys.argv[1:];rows={};cols=[]
for f in [out]*os.path.exists(out)+more:
    text=open(f,encoding='utf-8-sig').read().splitlines()
    if not text or not text[0].startswith('time,version'):print('not a log:',f);continue
    head=text[0].split(',');cols+=[c for c in head if c not in cols]
    for line in text[1:]:
        v=line.split(',')
        if len(v)!=len(head):print('skipped, wrong width:',f,line[:60]);continue
        d=dict(zip(head,v));k=(d['time'],d['version'],d['kind'],d['frames']);rows.setdefault(k,{}).update({c:x for c,x in d.items() if x or c not in rows[k]})
# The logs carry no year. By version first, so December does not come after January.
order=sorted(rows.values(),key=lambda d:([int(x) for x in d['version'].split('.')[:1]],float(d['version']),d['time']))
with open(out,'w',newline='') as o:
    w=csv.DictWriter(o,cols,restval='',lineterminator='\n');w.writeheader();w.writerows(order)
print(len(order),'rows')
