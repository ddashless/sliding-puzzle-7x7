# chain.py n "fixed" wfile restname outfile chain [chain...]   chain = tile groups separated by ';'
# Builds the tables of every group, last group first, and writes the chain file read by walk.
import sys,subprocess,os
n,fixed,wf,rest,out=sys.argv[1:6]; res=[]
for ch in sys.argv[6:]:
    g=[x.split() for x in ch.split(';')]; w=wf; parts=[]
    for i in range(len(g)-1,-1,-1):
        fx=sorted(fixed.split()+sum(g[:i],[]),key=int); tl=sorted(g[i],key=int)
        # the weights come from the later groups, so the name carries the whole tail
        p="tmp/c/"+rest+"_"+"-".join("".join(chr(48+int(t)) for t in sorted(h,key=int)) for h in g[i:])+"_"+n
        p=p.replace("\\","!").replace("`","~").replace("<","L").replace(">","G").replace("?","Q").replace(":","C").replace(";","S").replace("=","E").replace("@","T")
        if not os.path.exists(p+".log"):
            t=subprocess.run(["tmp/stage2",n," ".join(fx)," ".join(tl),w,p,"9999"],capture_output=True,text=True).stdout
            assert " ALL REACHED" in t and "NOT ALL" not in t,(ch,i,t[-300:]); open(p+".log","w").write(t); print(ch,i,[l for l in t.split("\n") if "MAX" in l],flush=True)
        parts.append(" ".join(tl)+"|"+w+"|"+p); w=p+".log"
    res.append(";".join(reversed(parts)))
open(out,"w").write("\n".join(res)+"\n")
