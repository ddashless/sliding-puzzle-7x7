# every state whose exact value is above the target must be listed (itself or its mirror), and no listed value may be below the exact one
import sys,numpy as np
ts=list(map(int,sys.argv[1].split()));t=int(sys.argv[2]);k=len(ts)
base=int(np.fromfile('tmp/t4/truth.byte',dtype=np.int32,count=1)[0]); Y=np.memmap('tmp/t4/truth.byte',dtype=np.uint8,mode='r',offset=4)
mir=lambda c:c%4*4+c//4
def idx(p,b):
    x=0
    for q in p:x=x*16+q
    return x*16+b
listed=set();low=0;n=0
for l in open('tmp/t4/left.txt'):
    v,b,*p=map(int,l.split());n+=1;i=idx(p,b);low+=v<int(Y[i])+base;listed.add(i)
    d={mir(a):mir(c) for a,c in zip(ts,p)};listed.add(idx([d[a] for a in ts],mir(b)))
true=[]
for s in range(0,len(Y),1<<26):
    a=Y[s:s+(1<<26)]; true.append(np.nonzero(a>t-base)[0]+s) if t>=base else None
true=np.concatenate(true).tolist()
miss=sum(i not in listed for i in true)
print("target",t,"exact states above",len(true),"listed",n,"with mirrors",len(listed),"MISSED",miss,"listed value below exact",low)
