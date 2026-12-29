import sys
f=lambda n:{tuple(sorted(l.split()[1:])+[l.split()[0]]) for l in open(n)}
o=f(sys.argv[1]); b=f('brute4.txt')
print('open',len(o),'truly above 88:',len(b),'missed by pair2 (must be 0):',len(b-o))
