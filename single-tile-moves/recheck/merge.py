# merge.py list newer out : keep the smaller proved value for every state
import sys
d={}
for l in open(sys.argv[1]): v,s=l.split(' ',1); d[s]=int(v)
n=0
for l in open(sys.argv[2]):
    v,s=l.split(' ',1); assert s in d
    if int(v)<d[s]: d[s]=int(v);n+=1
print("improved",n); open(sys.argv[3],'w').writelines("%d %s"%(v,s) for s,v in d.items())
