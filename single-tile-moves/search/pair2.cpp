// Pair refinement for sliding puzzle stages, see PROOF.md
#include <bits/stdc++.h>
#include <immintrin.h>
#include <omp.h>
#include <sys/mman.h>
typedef uint64_t u64;typedef uint32_t u32;typedef uint8_t u8;using namespace std;
template<class T>static T*al(u64 c){void*p=mmap(0,c*sizeof(T),PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0);if(p==MAP_FAILED){perror("mmap");exit(1);}madvise(p,c*sizeof(T),MADV_HUGEPAGE);return(T*)p;}
static int n,NN;static int colr(int c){return(c/n+c%n)&1;}static vector<int> nbr[64];
struct St{u64 fr;int k,M;vector<int> g;u64 C,mul[8];bool pack;u64*V=0,*X=0;vector<u64> hist;int maxl=0;u64 states=0,gi;
  void init(u64 f,const vector<int>&goal){fr=f;g=goal;k=g.size();M=__builtin_popcountll(fr);C=1;for(int i=k-1;i>=0;i--){mul[i]=C;C*=M-i;}pack=M<=32;gi=rank(g.data());}
  inline u64 rank(const int*p)const{u64 r=0,m=fr;for(int i=0;i<k;i++){r+=mul[i]*__builtin_popcountll(m&((1ull<<p[i])-1));m&=~(1ull<<p[i]);}return r;}
  inline u64 unrank(u64 y,int*p)const{u64 m=fr;for(int j=0;j<k;j++){int d=y/mul[j];y%=mul[j];p[j]=__builtin_ctzll(_pdep_u64(1ull<<d,m));m&=~(1ull<<p[j]);}return m;}
  // calls on(level, config, cells newly reached at this level) from its owning thread
  template<class F>void bfs(const vector<int>&off,F on){V=al<u64>(C);X=pack?0:al<u64>(C);u64 cl[2]={0,0},L0=0,R0=0;for(int c=0;c<NN;c++){if(fr>>c&1)cl[colr(c)]|=1ull<<c;if(c%n)L0|=1ull<<c;if(c%n!=n-1)R0|=1ull<<c;}u64 board=(1ull<<NN)-1;
    auto toX=[&](u64 cells){return pack?_pext_u64(cells,fr)<<32:cells;};u64*XX=pack?V:X;
    int lo=1<<30,hi=0,par=-1;for(int b=0;b<NN;b++)if(off[b]>=0){lo=min(lo,off[b]);hi=max(hi,off[b]);int q=(off[b]+colr(b))&1;if(par<0)par=q;if(par!=q)abort();}
    for(int l=lo;;l++){for(int b=0;b<NN;b++)if(off[b]==l)XX[gi]|=toX(1ull<<b);u64 cm=cl[(l+par)&1],cx=toX(cm),cnt=0;
      #pragma omp parallel reduction(+:cnt)
      {const int Q=64;u64 qi[Q],qb[Q];int qn=0;auto fl=[&]{for(int i=0;i<qn;i++){u64 xb=toX(qb[i]);u64 x=XX[qi[i]],v=pack?x<<32:V[qi[i]];if(!(x&xb)&&!(v&xb))__atomic_fetch_or(&XX[qi[i]],xb,__ATOMIC_RELAXED);}qn=0;};
       #pragma omp for schedule(dynamic,4096)
       for(u64 i=0;i<C;i++){u64 x=XX[i];if(!(x&cx))continue;__atomic_fetch_and(&XX[i],~cx,__ATOMIC_RELAXED);u64 xc=pack?_pdep_u64(x>>32,fr):x,v=pack?_pdep_u64(x&0xffffffffu,fr):V[i];u64 f=xc&cm&~v;if(!f)continue;
         __atomic_fetch_or(&V[i],pack?_pext_u64(f,fr):f,__ATOMIC_RELAXED);v|=f;cnt+=__builtin_popcountll(f);on(l,i,f);
         int p[8];u64 m=unrank(i,p);u64 nb=((f&L0)>>1|(f&R0)<<1|f>>n|(f<<n&board))&m&~v;if(nb)__atomic_fetch_or(&XX[i],toX(nb),__ATOMIC_RELAXED);
         for(int j=0;j<k;j++)for(int q:nbr[p[j]])if(f>>q&1){int o=p[j];p[j]=q;u64 z=rank(p);p[j]=o;_mm_prefetch((char*)&XX[z],_MM_HINT_T0);if(!pack)_mm_prefetch((char*)&V[z],_MM_HINT_T0);qi[qn]=z;qb[qn++]=1ull<<o;if(qn==Q)fl();}}
       fl();}
      states+=cnt;hist.resize(l+1);hist[l]=cnt;if(cnt)maxl=l;else if(l>hi+1&&l>maxl+1)break;}
    if(states!=C*(M-k)){puts("not every placement is solvable");exit(1);}munmap(V,C*8);if(X)munmap(X,C*8);V=X=0;}
};
struct Path{int len,b;u8 to[64];u8 mv[400];}; // to[c] = where the tile on cell c goes; b = final empty cell
static int MARG=getenv("MARG")?atoi(getenv("MARG")):6,NOFF[64],T,lowb,CAP=1<<29;static u64 f1;
struct Dis{St A,B;u64*M2;u8*D;bool by;int cap,m1,m2;u64 stride;int idx[64],mx[64];
  void stage1(vector<vector<u64>>*deep,int keep){vector<int> o(NN,-1);for(int b=0;b<NN;b++)if((B.fr>>b&1))o[b]=colr(b);M2=al<u64>(A.C);
    A.bfs(o,[&](int l,u64 i,u64 f){if(l>>1&1)M2[i]|=f;if(deep&&l>=keep)while(f){int b=__builtin_ctzll(f);f&=f-1;(*deep)[omp_get_thread_num()].push_back(i*64+b);}});m1=A.maxl;}
  void stage2(){by=B.C*B.M<(3ull<<29);cap=by?255:15;stride=by?B.M:(B.M+1)/2;D=al<u8>(B.C*stride);for(int b=0;b<NN;b++)idx[b]=B.fr>>b&1?__builtin_popcountll(B.fr&((1ull<<b)-1)):-1;
    vector<int> o(NN,-1);u64 f3=B.fr;for(int x:B.g)f3&=~(1ull<<x);for(int b=0;b<NN;b++)if(f3>>b&1)o[b]=NOFF[b];
    for(int b=0;b<NN;b++)mx[b]=-1;B.bfs(o,[&](int l0,u64 i,u64 f){while(f){int b=__builtin_ctzll(f);f&=f-1;mx[b]=l0;int l=min(l0,CAP-colr(b));if(l<=lowb+colr(b))continue;int q=min(cap,(l-lowb-colr(b))/2);if(by)D[i*stride+idx[b]]=q;else D[i*stride+idx[b]/2]|=q<<(idx[b]&1?4:0);}});m2=min(B.maxl,CAP);}
  inline int get(u64 z,int b)const{int d=by?D[z*stride+idx[b]]:D[z*stride+idx[b]/2]>>(idx[b]&1?4:0)&15;return d==cap?1000:d;} // the top value means "this or worse"
  inline int lev(u64 i,int b)const{return (int)((M2[i]>>b&1)*2+colr(b));} // distance mod 4 (its parity is the colour)
  void walk(const int*p0,int b0,int wander,Path&P,mt19937&r,const u8*pre=0,int cut=0)const{int p[8];memcpy(p,p0,sizeof(int)*A.k);u8 at[64];for(int x=0;x<NN;x++)at[x]=x;int b=b0,last=-1;P.len=0;u64 i=A.rank(p);
    auto step=[&](int q){for(int j=0;j<A.k;j++)if(p[j]==q){p[j]=b;i=A.rank(p);break;}at[b]=at[q];last=b;b=q;if(P.len>=400)abort();P.mv[P.len++]=q;};
    for(int s=0;s<cut;s++)step(pre[s]);
    for(int s=0;s<wander;s++){int o[4],m=0;for(int q:nbr[b])if((f1>>q&1)&&q!=last)o[m++]=q;if(!m)break;step(o[r()%m]);}
    while(i!=A.gi){int L=lev(i,b),o[4],m=0;for(int q:nbr[b])if(f1>>q&1){int e=-1;for(int j=0;j<A.k;j++)if(p[j]==q)e=j;u64 z=i;if(e>=0){p[e]=b;z=A.rank(p);p[e]=q;}if(lev(z,q)==((L+3)&3))o[m++]=q;}if(!m)abort();step(o[r()%m]);}
    for(int x=0;x<NN;x++)if(x!=b)P.to[at[x]]=x;P.b=b;}
};
static int wanderlen(int t,mt19937&r){return t<8?0:t<40?(int)(r()%4)*2:t<400?(int)(r()%8)*2:(int)(r()%14)*2;}
// ./pair2 n walls base|@file T from to A1/B1 [A2/B2 ...]   ([from,to) = slice of the sorted-then-shuffled list of deep S1 states; to 0 = all)
int main(int c,char**v){n=atoi(v[1]);NN=n*n;auto LL=[](string a){vector<int> g;stringstream s(a);string t;while(getline(s,t,','))if(t!="-")g.push_back(stoi(t));return g;};auto w=LL(v[2]);T=atoi(v[4]);if(getenv("CAP"))CAP=atoi(getenv("CAP"));
  for(int x=0;x<NN;x++){if(x%n)nbr[x].push_back(x-1);if(x%n!=n-1)nbr[x].push_back(x+1);if(x>=n)nbr[x].push_back(x-n);if(x+n<NN)nbr[x].push_back(x+n);}
  if(v[3][0]=='@'){ifstream f(v[3]+1);for(int b=0;b<NN;b++)if(!(f>>NOFF[b]))return 1;}else for(int b=0;b<NN;b++)NOFF[b]=atoi(v[3])-colr(b);
  for(int b=0;b<NN;b++)if((NOFF[b]>=0&&((NOFF[b]+colr(b))&1))||T&1||(CAP&1)){puts("totals must have the parity of the empty cell's colour");return 1;}
  f1=(1ull<<NN)-1;for(int x:w)f1&=~(1ull<<x);auto tr=[&](int x){return x%n*n+x/n;};vector<Dis> ds;u64 un=0;
  for(int a=7;a<c;a++){string s=v[a];auto g1=LL(s.substr(0,s.find('/'))),g2=LL(s.substr(s.find('/')+1));u64 f2=f1;for(int x:g1)f2&=~(1ull<<x);u64 u=0;for(int x:g1)u|=1ull<<x;for(int x:g2)u|=1ull<<x;if(a==7)un=u;else if(u!=un){puts("dissections must cover the same cells");return 1;}Dis d;d.A.init(f1,g1);d.B.init(f2,g2);ds.push_back(d);}
  bool mir=true;for(int x=0;x<NN;x++){mir&=(f1>>x&1)==(f1>>tr(x)&1)&&(un>>x&1)==(un>>tr(x)&1);if((f1&~un)>>x&1)mir&=NOFF[x]==NOFF[tr(x)];}
  double t0=omp_get_wtime();auto tm=[&]{return omp_get_wtime()-t0;};int th=omp_get_max_threads();Dis&P1=ds[0];St&A=P1.A,&B=P1.B;vector<vector<u64>> deep(th);
  // S1 depth, then the list of S1 states that can exceed T
  int maxoff=0;{u64 f3=B.fr;for(int x:B.g)f3&=~(1ull<<x);for(int b=0;b<NN;b++)if(f3>>b&1)maxoff=max(maxoff,NOFF[b]);}
  int keep=getenv("KEEP")?atoi(getenv("KEEP")):0;P1.stage1(getenv("REDO")?0:&deep,keep);lowb=T-P1.m1-MARG;lowb-=lowb&1;P1.stage2();printf("mirror %s; S1 max %d (%lu states), S2+rest max %d (%lu states), plain sum %d, target %d, %.0fs\n",mir?"used":"not used",P1.m1,A.states,P1.m2,B.states,P1.m1+P1.m2,T,tm());if(getenv("OFFOUT")){ofstream f(getenv("OFFOUT"));for(int b=0;b<NN;b++)f<<P1.mx[b]<<(b%n==n-1?'\n':' ');}if(!getenv("REDO")&&keep+P1.m2>T+1){puts("KEEP too high");return 1;}
  if(!P1.by&&P1.m2>lowb+2*P1.cap+1)puts("note: top table value is open ended");
  for(size_t i=1;i<ds.size();i++){ds[i].stage1(0,0);ds[i].stage2();printf("  dissection %zu: %d + %d, %.0fs\n",i,ds[i].m1,ds[i].m2,tm());}fflush(stdout);
  int nd=ds.size(),MAXW=getenv("MAXW")?atoi(getenv("MAXW")):20000;
   auto single=[&](const int*pg,int b0,mt19937&r,u64&fw){int pm[64];if(mir)for(int g=0;g<NN;g++)if(un>>g&1)pm[tr(g)]=tr(pg[g]);
     // local search: keep the best path so far, cut it at a random point, wander a little and finish it optimally again
     int E=nd*(mir?2:1),RS=0;static const int R0=getenv("R0")?atoi(getenv("R0")):60,WM=getenv("WM")?atoi(getenv("WM")):4,WK=getenv("WK")?atoi(getenv("WK")):3,IN=getenv("IN")?atoi(getenv("IN")):20;for(int st=0,used=0;used<MAXW;st++,used+=RS){int e=st%E;RS=min(1500,R0<<min(st/E,8));const Dis&d=ds[e%nd];const int*q=e>=nd?pm:pg;int bb=e>=nd?tr(b0):b0;int p[8];for(int j=0;j<d.A.k;j++)p[j]=q[d.A.g[j]];Path X,Y;int best=1<<30;
       for(int t=0;t<RS;t++){if(t<IN)d.walk(p,bb,st<E?0:(int)(r()%8)*2,Y,r);else d.walk(p,bb,(int)(r()%WM)*(1+(int)(r()%WK)),Y,r,X.mv,r()%(X.len+1));fw++;
         int z[8];for(int j=0;j<d.B.k;j++)z[j]=Y.to[q[d.B.g[j]]];int tot=Y.len+colr(Y.b)+lowb+2*d.get(d.B.rank(z),Y.b);if(tot<=T)return true;if(tot<=best){best=tot;X=Y;}}}return false;};
  if(getenv("REDO")){vector<array<int,65>> R;{ifstream f(getenv("REDO"));string l;while(getline(f,l)){array<int,65> a{};stringstream q(l);q>>a[64];int g,x;char ch;while(q>>g>>ch>>x)a[g]=x;R.push_back(a);}}ofstream o(getenv("OPEN")?getenv("OPEN"):"open3.txt");u64 fw=0;int bad=0;
    #pragma omp parallel for schedule(dynamic) reduction(+:fw,bad)
    for(size_t i=0;i<R.size();i++){mt19937 r(i+99);if(!single(R[i].data(),R[i][64],r,fw)){bad++;
      #pragma omp critical
      {o<<R[i][64];for(int g=0;g<NN;g++)if(un>>g&1)o<<' '<<g<<':'<<R[i][g];o<<'\n';}}}
    printf("redo: %zu positions, %lu walks, still OPEN %d, %.0fs\n",R.size(),fw,bad,tm());return 0;}
  // worst S2 placements per empty cell, worst first; value q means total lowb+colour+2q
  int need=T-P1.m1,qmin=(need-lowb)/2,Q=P1.cap+1;vector<vector<u64>> lst(NN),cnt(NN,vector<u64>(Q+1,0));
  {vector<u64> h(th*(u64)NN*Q,0);for(int pass=0;pass<2;pass++){
    if(pass){for(int b=0;b<NN;b++){u64 s=0;for(int q=Q-1;q>=0;q--){for(int t=0;t<th;t++){u64&x=h[(t*(u64)NN+b)*Q+q];u64 y=x;x=s;s+=y;}cnt[b][q]=s;}lst[b].resize(s);}}
    #pragma omp parallel
    {int t=omp_get_thread_num();
     #pragma omp for schedule(static)
     for(u64 i=0;i<B.C;i++){int p[8];u64 cs=0;bool dec=false;for(u64 m=B.fr;m;m&=m-1){int b=__builtin_ctzll(m),q=P1.by?P1.D[i*P1.stride+P1.idx[b]]:P1.D[i*P1.stride+P1.idx[b]/2]>>(P1.idx[b]&1?4:0)&15;if(!q||lowb+colr(b)+2*q<=need)continue;u64&x=h[(t*(u64)NN+b)*Q+q];
       if(!pass)x++;else{if(!dec){B.unrank(i,p);cs=0;for(int j=0;j<B.k;j++)cs|=(u64)p[j]<<(8*j);dec=true;}lst[b][x++]=cs;}}}}}}
  vector<u64> S;for(auto&d:deep){S.insert(S.end(),d.begin(),d.end());vector<u64>().swap(d);}sort(S.begin(),S.end());{mt19937_64 r(1);for(size_t i=S.size();i>1;i--)swap(S[i-1],S[r()%i]);}
  u64 nl=0;for(auto&l:lst)nl+=l.size();size_t from=atoll(v[5]),to=atoll(v[6]);if(!to||to>S.size())to=S.size();printf("S2 list %lu, S1 list %zu, slice %zu to %zu\n",nl,S.size(),from,to);fflush(stdout);
  u64 pairs=0,looks=0,hard=0,fail=0,fw=0,todo=0;size_t done=0;FILE*ff=fopen(getenv("OPEN")?getenv("OPEN"):"open2.txt","w");double t1=tm();
  size_t SL=getenv("SL")?atoll(getenv("SL")):1000000;for(size_t lo=from;lo<to;lo+=SL){size_t hi=min(to,lo+SL);u64 f0=fail;
  #pragma omp parallel reduction(+:pairs,looks,hard,fail,fw,todo)
  {mt19937 r(omp_get_thread_num()*1000003+lo+7);const int CH=4096,NP=getenv("NP")?atoi(getenv("NP")):200,NM=getenv("NM")?atoi(getenv("NM")):20;vector<Path> pc(NP);vector<char> mi(NP);
   #pragma omp for schedule(dynamic,64)
   for(size_t s=lo;s<hi;s++){int p[8];A.unrank(S[s]/64,p);int b0=S[s]&63;P1.walk(p,b0,0,pc[0],r);int np=1;int b1=pc[0].b;auto&L=lst[b1];
     // bad for this path: total > T - len, i.e. q > (T-len-colour-lowb)/2
     int q0=(T-pc[0].len-colr(b1)-lowb)/2+1;u64 nb=q0>=Q?(P1.by?0:cnt[b1][Q-1]):cnt[b1][max(q0,1)];if(q0<qmin)abort();if(!nb)continue;todo++;pairs+=nb;u8 inv[64];for(int x=0;x<NN;x++)if(x!=b0)inv[pc[0].to[x]]=x;
     vector<array<u8,64>> mp(NP);vector<int> bud(NP);u32 liv[CH];
     for(u64 c0=0;c0<nb;c0+=CH){int N=min<u64>(CH,nb-c0);for(int i=0;i<N;i++)liv[i]=i;
       for(int t=1;t<NP&&N;t++){if(t>15+NM*N)break;
         if(t==np){P1.walk(p,b0,wanderlen(t,r),pc[t],r);np++;bud[t]=T-pc[t].len-colr(pc[t].b);for(int x=0;x<NN;x++)if(x!=b1)mp[t][x]=pc[t].to[inv[x]];}
         if(bud[t]<lowb)continue;int qb=(bud[t]-lowb)/2,ib=pc[t].b,k2=0;const int AH=16;u64 z[AH];int bi=P1.by?P1.idx[ib]:P1.idx[ib]/2;looks+=N;
         for(int i=0;i<N;i+=AH){int m=min(AH,N-i);for(int j=0;j<m;j++){u64 cs=L[c0+liv[i+j]];int q[8];for(int a=0;a<B.k;a++)q[a]=mp[t][cs>>(8*a)&255];z[j]=B.rank(q);_mm_prefetch((char*)&P1.D[z[j]*P1.stride+bi],_MM_HINT_T0);}
           for(int j=0;j<m;j++)if(P1.get(z[j],ib)>qb)liv[k2++]=liv[i+j];}
         N=k2;}
       for(int i=0;i<N;i++){hard++;int pg[64]={0};for(int j=0;j<A.k;j++)pg[A.g[j]]=p[j];u64 cs=L[c0+liv[i]];for(int j=0;j<B.k;j++)pg[B.g[j]]=inv[cs>>(8*j)&255];
         if(!single(pg,b0,r,fw)){fail++;
           #pragma omp critical
           {fprintf(ff,"%d",b0);for(int g=0;g<NN;g++)if(un>>g&1)fprintf(ff," %d:%d",g,pg[g]);fprintf(ff,"\n");}}}}
     }
   #pragma omp atomic
   done++;
  }
  fflush(ff);printf("T %d slice %zu %zu OPEN %lu, so far pairs %lu hard %lu walks %lu, %.0fs\n",T,lo,hi,fail-f0,pairs,hard,fw,tm()-t1);fflush(stdout);}
  fclose(ff);printf("target %d: S1 states %zu, %lu of them with bad pairs, pairs %lu, lookups %lu, hard %lu (%lu walks), OPEN %lu, %.0fs%s\n",T,to-from,todo,pairs,looks,hard,fw,fail,tm()-t1,!fail&&from==0&&to==S.size()?" PROVED":"");}
