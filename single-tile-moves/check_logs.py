# Checks that the saved logs cover the whole list of cases with nothing left open. It does not repeat the search.
import re
r=lambda f:open('logs/'+f).read()
def check(main,redo,opened,n,states,s1,s2,target,total,bad):
    t=r(main)
    assert 'S1 max %d (%d states), S2+rest max %d (%d states)'%(s1[0],s1[1],s2[0],s2[1]) in t and 'target %d'%target in t
    sl=[tuple(map(int,x)) for x in re.findall(r'^T %d slice (\d+) (\d+) OPEN (\d+),'%target,t,re.M)]
    assert sl[0][0]==0 and sl[-1][1]==total and all(a[1]==b[0] for a,b in zip(sl,sl[1:]))
    assert re.search(r'^S2 list \d+, S1 list %d, slice 0 to %d$'%(total,total),t,re.M)
    end=re.search(r'^target %d: S1 states %d, .* pairs (\d+), lookups .* OPEN (\d+),'%(target,total),t,re.M)
    left=sum(x[2] for x in sl); assert int(end[2])==left and int(end[1])==bad
    files=[r(opened%i).splitlines() for i in range(n)]
    assert len(files[0])==len(set(files[0]))==left
    steps=[(int(a),int(b)) for a,b in re.findall(r'^redo: (\d+) positions, .* still OPEN (\d+),',r(redo),re.M)]
    assert len(steps)==n-1
    for (a,b),f,g in zip(steps,files,files[1:]):
        assert len(f)==a and len(g)==len(set(g))==b and set(g)<=set(f)   # nothing is dropped without being counted as solved
    assert not files[-1]
    print(f'{states}: {len(sl)} slices, {total:,} first-stage states, {bad:,} bad combinations, {left:,} open after the main run, {len(files[-1])} after {n-1} longer searches')
check('seven-b-540.log','seven-b-540-redo.log','open7b-540-%d.txt',20,'7x7, target 540',(102,130320960),(462,78960960),540,4733980,694092693)
hist={(m[1],m[2]):(int(m[3]),int(m[4]),list(map(int,m[5].split()))) for m in re.finditer(r'^n(\d) walls \S+ goal (\S+) max (\d+) states (\d+): ([\d ]+)$',r('stage-histograms.log'),re.M)}
for key,mx,states,least,want in ((('7','3,4,5,6'),102,130320960,79,4733980),(('7','0,1,2,7,14'),120,10068347520,0,10068347520)):
    m,n,h=hist[key]; assert m==mx==max(i for i,x in enumerate(h) if x) and n==sum(h)==states and sum(h[least:])==want
assert re.search(r'stage 0,1,2,7,14: total so far 658 (?!.*INCOMPLETE)',r('seven-first-stage-658.log'))
print('the numbers of first-stage states match a separate count')
# separate recheck
import gzip
R='../recheck/logs/'
rows=lambda t:{l.split(' ',1)[1]:int(l.split()[0]) for l in t.splitlines()}
L={f:rows(gzip.open('recheck/%s.txt.gz'%f,'rt').read()) for f in ('L542-final','L540b9','L658-final2')}
full=set(L['L658-final2']); new=[k for k in L['L542-final'] if k not in full]
assert len(L['L542-final'])==2715815 and len(L['L540b9'])==881524 and set(L['L540b9'])<=full
d=r(R+'walk7-542-diff.log'); sides=sum(k.split()[0] in ('9','15') for k in new)   # empty cell at 9 or 15: covered by the list at 540
assert sides==16980 and 'tested %d, '%(len(new)-sides+2) in d and all(L['L658-final2'][k]==543 for k in re.findall(r'^543 (.*)$',d,re.M))
step=[tuple(map(int,x)) for x in re.findall(r'^tested (\d+), still above 542: (\d+),',d,re.M)]
assert all(a[1]==b[0] for a,b in zip(step,step[1:])) and step[-1][1]==len(re.findall(r'^543 ',d,re.M))==2
j=r(R+'join7-658-final.log'); assert 'hard A states 12171419,' in j and re.search(r'^target 658: .* LEFT 0$',j,re.M)
assert 'LEFT 2715815' in r(R+'walk7-542-final.log') and 'LEFT 881524' in r(R+'walk7-540-empty9-final.log')
print('separate recheck: joined with a list of %d positions, 0 left'%len(L['L658-final2']))
assert 'total so far 656' in open('logs/seven-first-stage-656.log').read()
print('540 for the second part, 658 in total; 656 with the 6x6 at 368, and 654 at 366 by the same rule')

