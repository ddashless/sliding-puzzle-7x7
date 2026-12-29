# exceptional second-part states with the empty cell at 9 or 15, plus their mirror images (9 and 15 swap); smaller proved value kept
import sys
T=[3,4,5,6,21,28,35,42]; mir=lambda c:c%7*7+c//7; d={}
for z,f in enumerate(sys.argv[1:]): # second list: a state absent from the first (complete above 542) costs at most 541, as cells 9 and 15 are odd
    for l in open(f):
        x=list(map(int,l.split())); assert x[1] in (9,15)
        p=dict(zip(T,x[2:])); m=[mir(p[mir(t)]) for t in T]
        for s in ((x[1],)+tuple(x[2:]),(24-x[1],)+tuple(m)): d[s]=min(d.get(s,541 if z else 999),x[0])
# states only in the first list may in truth be at most 540 already; keeping their value is still a true bound
for s,v in d.items(): print(v,*s)
