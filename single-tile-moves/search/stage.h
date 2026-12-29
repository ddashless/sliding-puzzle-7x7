// Sliding puzzle, single-tile moves. One stage: put k tiles on their goal cells on an n x n board where some cells are already finished (walls).
// State = cells of the k tiles + empty cell. Backward BFS from the goal; a goal state with the empty cell at b starts at level off[b]
// (= moves the later stages may still need). Result: for each empty cell b, the worst total over all placements of the k tiles.
#pragma once
#include <bits/stdc++.h>
#include <immintrin.h>
#include <omp.h>
#include <sys/mman.h>
typedef uint64_t u64;using namespace std;
struct Stage{int n;u64 freec;vector<int> goal;vector<int> res;vector<u64> hist;u64 states=0;int maxl=0;double secs=0;
  static u64*al(u64 c){void*p=mmap(0,c*8,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0);if(p==MAP_FAILED){perror("mmap");exit(1);}madvise(p,c*8,MADV_HUGEPAGE);return(u64*)p;}
  // off[b] for the cells left free after this stage; -1 elsewhere
  bool run(int n_,u64 fr,const vector<int>&g,const vector<int>&off){n=n_;freec=fr;goal=g;double t0=omp_get_wtime();int k=g.size(),M=__builtin_popcountll(fr);u64 C=1;vector<u64> mul(k);for(int i=k-1;i>=0;i--){mul[i]=C;C*=M-i;}
    u64*V=al(C),*X=al(C);u64 col[2]={0,0};for(int c=0;c<n*n;c++)if(fr>>c&1)col[(c/n+c%n)&1]|=1ull<<c;
    u64 L0=0,R0=0;for(int c=0;c<n*n;c++){if(c%n)L0|=1ull<<c;if(c%n!=n-1)R0|=1ull<<c;}
    vector<u64> adj(n*n,0);for(int c=0;c<n*n;c++){u64 b=1ull<<c;adj[c]=(((b&L0)>>1)|((b&R0)<<1)|(b>>n)|(c+n<n*n?b<<n:0))&fr;}
    auto rank=[&](const int*p){u64 r=0,m=fr;for(int i=0;i<k;i++){r+=mul[i]*__builtin_popcountll(m&((1ull<<p[i])-1));m&=~(1ull<<p[i]);}return r;};
    u64 gi=rank(g.data());int lo=1<<30,hi=0,par=-1;for(int b=0;b<n*n;b++)if(off[b]>=0){lo=min(lo,off[b]);hi=max(hi,off[b]);int q=(off[b]+b/n+b%n)&1;if(par<0)par=q;if(par!=q){puts("parity");exit(1);}}
    vector<atomic<int>> r(n*n);for(auto&x:r)x=-1;states=0;u64 board=n*n==64?~0ull:(1ull<<n*n)-1;
    for(int l=lo;;l++){for(int b=0;b<n*n;b++)if(off[b]==l)X[gi]|=1ull<<b;u64 cm=col[(l+par)&1];u64 cnt=0,seen=0;
      #pragma omp parallel reduction(+:cnt) reduction(|:seen)
      {const int Q=64;u64 qi[Q],qb[Q];int qn=0;auto fl=[&]{for(int i=0;i<qn;i++)if((X[qi[i]]&qb[i])==0&&(V[qi[i]]&qb[i])==0)__atomic_fetch_or(&X[qi[i]],qb[i],__ATOMIC_RELAXED);qn=0;};
       #pragma omp for schedule(dynamic,4096)
       for(u64 i=0;i<C;i++){u64 x=X[i];if(!(x&cm))continue;__atomic_fetch_and(&X[i],~cm,__ATOMIC_RELAXED);u64 f=x&cm&~V[i];if(!f)continue;__atomic_fetch_or(&V[i],f,__ATOMIC_RELAXED);cnt+=__builtin_popcountll(f);seen|=f;
         int p[8];u64 m=fr,y=i;for(int j=0;j<k;j++){int d=y/mul[j];y%=mul[j];p[j]=__builtin_ctzll(_pdep_u64(1ull<<d,m));m&=~(1ull<<p[j]);}
         u64 nb=((f&L0)>>1|(f&R0)<<1|f>>n|(f<<n&board))&m&~V[i];if(nb)__atomic_fetch_or(&X[i],nb,__ATOMIC_RELAXED);
         for(int j=0;j<k;j++){u64 a=adj[p[j]]&f;while(a){int q=__builtin_ctzll(a);a&=a-1;int o=p[j];p[j]=q;u64 z=rank(p);p[j]=o;_mm_prefetch((char*)&X[z],_MM_HINT_T0);_mm_prefetch((char*)&V[z],_MM_HINT_T0);qi[qn]=z;qb[qn++]=1ull<<o;if(qn==Q)fl();}}}
       fl();}
      states+=cnt;hist.push_back(cnt);for(int b=0;b<n*n;b++)if(seen>>b&1)r[b]=l;if(cnt)maxl=l;else if(l>hi+1&&l>maxl+1)break;}
    res.assign(n*n,-1);for(int b=0;b<n*n;b++)res[b]=r[b];munmap(V,C*8);munmap(X,C*8);secs=omp_get_wtime()-t0;return states==C*(M-k);}
};
