// Two joined stages: A tiles first, then B tiles, then a rest of known cost.
// Every state of stage A whose bound (steps + worst B) is above the target is walked to its end. Only the B placements
// that are really bad at that end can fail; they are carried back along the walk and listed as complete states.
// Each failing state is then solved explicitly by other walks, including the mirrored order. What is left is written out.
// usage: walk n "fixed" "A" wA prefixA "B" wB prefixB target tries leftfile
// optional files named in the environment: EXTRA (first stages inside A plus an exact table), CHAINS (other orders)
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <omp.h>
using namespace std; typedef uint64_t u64;
#define DIE(...) do{fprintf(stderr,__VA_ARGS__);exit(1);}while(0)
#define CHECK(x) do{if(!(x))DIE("check failed line %d\n",__LINE__);}while(0)
static vector<int> ints(const char*s){vector<int>v;stringstream ss(s);int x;while(ss>>x)v.push_back(x);return v;}
int n;
struct Stage{ int m=0,k; vector<int> tiles; int id[64],cell[64],w[64]; int nbc[64],nb[64][4]; vector<uint32_t> t32; vector<u64> t64; string pre; bool notable=false;
  void load(vector<int> fixed,vector<int> T,const char*wf,const char*prefix){ tiles=T;k=T.size();pre=prefix; for(int i=0;i<64;i++){id[i]=-1;w[i]=-1;nbc[i]=0;}
    for(int i=0;i<n*n;i++)if(find(fixed.begin(),fixed.end(),i)==fixed.end()){id[i]=m;cell[m++]=i;}
    for(int c=0;c<n*n;c++)if(id[c]>=0)for(int d=0;d<4;d++){int r=c/n+(d==0)-(d==1),q=c%n+(d==2)-(d==3);if(r<0||q<0||r>=n||q>=n||id[r*n+q]<0)continue;nb[c][nbc[c]++]=r*n+q;}
    ifstream f(wf);CHECK(f);string l;while(getline(f,l)){int x,y;if(sscanf(l.c_str(),"W %d %d",&x,&y)==2)w[x]=y;}
    if(notable)return;
    u64 size=1;for(int i=0;i<k;i++)size*=m; FILE*g=fopen((pre+".bit").c_str(),"rb");CHECK(g);
    if(m<=32){t32.resize(size);CHECK(fread(t32.data(),4,size,g)==size);}else{t64.resize(size);CHECK(fread(t64.data(),8,size,g)==size);} CHECK(fgetc(g)==EOF);fclose(g);}
  bool bit(const int*pos,int b)const{u64 x=0;for(int i=0;i<k;i++)x=x*m+id[pos[tiles[i]]];return (m<=32?t32[x]:t64[x])>>id[b]&1;}
  bool home(const int*pos)const{for(int t:tiles)if(pos[t]!=t)return false;return true;}
};
// Board: pos[tile]=cell for followed tiles, at[cell]=tile or -1, b=empty cell
struct Board{ int pos[64]; int at[64]; int b; void go(int c){int t=at[c];at[b]=t;if(t>=0)pos[t]=b;at[c]=-1;b=c;} };
// walk down from the current state; returns steps; the end satisfies w[b]==remaining value. val<0: value unknown.
// seq (optional) receives the cells visited by the empty square.
int down(const Stage&S,Board&B,unsigned&rng,vector<int>*seq){ int steps=0; 
  // the value mod 4 is known: parity from the empty cell and the weights, second bit from the table
  auto par=[&](int c){return (c/n+c%n)&1;}; int base=-1; for(int c=0;c<n*n;c++)if(S.id[c]>=0&&S.w[c]>=0){base=(S.w[c]+par(c))&1;break;}
  auto mod4=[&](){return 2*S.bit(B.pos,B.b)+((par(B.b)+base)&1);};
  int v=mod4();
  for(;;){ if(S.home(B.pos)&&S.w[B.b]>=0&&(S.w[B.b]&3)==v) { return steps; }
    int c=S.nbc[B.b],s=(rng=rng*1664525u+1013904223u)>>16; bool ok=false; int from=B.b;
    for(int j=0;j<c;j++){int q=S.nb[from][(j+s)%c]; B.go(q); if(mod4()==((v+3)&3)){ok=true;break;} B.go(from);}
    CHECK(ok); v=(v+3)&3; steps++; if(seq)seq->push_back(B.b); CHECK(steps<400);} }
atomic<unsigned long long> win[64],bwin[3];
Stage A,B; vector<vector<Stage*>> chains; // other orders, from the file named in CHAINS
int solve(Board X,unsigned&rng,int which){ int s=0; if(which<0){s=down(A,X,rng,0);s+=down(B,X,rng,0);CHECK(B.home(X.pos)&&A.home(X.pos));return s+B.w[X.b];}
  for(Stage*g:chains[which])s+=down(*g,X,rng,0); CHECK(B.home(X.pos)&&A.home(X.pos)); return s+B.w[X.b]; }
// listed B states (value >= listmin) in an open-addressing table: key -> value; absent means value < listmin
struct Top{ vector<u64> t; u64 mask; static u64 mix(u64 x){x*=0x9E3779B97F4A7C15ull;return x^(x>>29);}
  void init(u64 cnt){u64 s=1024;while(s<cnt*2)s*=2;t.assign(s,0);mask=s-1;} void put(u64 key,int v){u64 i=mix(key)&mask;while(t[i])i=(i+1)&mask;t[i]=key*1024+v;}
  int get(u64 key)const{u64 i=mix(key)&mask;while(t[i]){if(t[i]>>10==key)return t[i]&1023;i=(i+1)&mask;}return -1;} } topB;
// Beam search on complete states. Each node carries the exact first-stage values of several orders (plain and mirrored),
// updated by one table bit per move. Promising nodes are finished by real walks, so every success is a real solution.
int mir(int c); bool symg; int targetg; atomic<unsigned long long> bcalls,bnodes,bwalks;
Board mirror(const Board&Y){ Board M; memset(&M,-1,sizeof M); M.b=mir(Y.b); for(int q=0;q<n*n;q++)if(Y.at[q]>=0){M.at[mir(q)]=mir(Y.at[q]);M.pos[mir(Y.at[q])]=mir(q);} return M; }
struct Node{ u64 ix[12]; short v[12]; unsigned char p[12]; unsigned char b; int sc; };
struct BeamSetup{ int s=0,nv=0,k=0; const Stage*S[12]; int wh[12]; int tl[12]; int64_t pw[12][12]; int cellid[12][64]; } bs_; // filled once
void beamsetup(){ auto&g=bs_; g.S[0]=&A;g.wh[0]=-1;g.s=1; for(size_t i=0;i<chains.size()&&g.s<6;i++){g.S[g.s]=chains[i][0];g.wh[g.s++]=i;} g.nv=symg?2*g.s:g.s;
  for(int t:A.tiles)g.tl[g.k++]=t; for(int t:B.tiles)g.tl[g.k++]=t;
  for(int i=0;i<g.nv;i++){ const Stage&Q=*g.S[i%g.s]; bool m=i>=g.s; for(int c=0;c<n*n;c++)g.cellid[i][c]=Q.id[m?mir(c):c]; for(int j=0;j<g.k;j++){ int t=m?mir(g.tl[j]):g.tl[j]; int64_t w=1; g.pw[i][j]=0; for(int z=Q.k-1;z>=0;z--){if(Q.tiles[z]==t)g.pw[i][j]=w;w*=Q.m;} } } }
int beam(const Board&Y,int width,int depth,int evals,unsigned&rng,int&dep){ bcalls++; const auto&G=bs_; const int nv=G.nv,k=G.k;
  Node r; r.b=Y.b; Board YM=mirror(Y); for(int j=0;j<k;j++)r.p[j]=Y.pos[G.tl[j]];
  for(int i=0;i<nv;i++){Board z=i<G.s?Y:YM; const Stage&g=*G.S[i%G.s]; int l=down(g,z,rng,0); r.v[i]=l+g.w[z.b]; r.ix[i]=0; for(int j=0;j<k;j++)r.ix[i]+=G.pw[i][j]*G.cellid[i][r.p[j]];}
  auto score=[&](Node&x){int a=9999,c=9999;for(int i=0;i<nv;i++){int y=x.v[i];if(y<a){c=a;a=y;}else if(y<c)c=y;} x.sc=a*4+c;};
  score(r); static thread_local vector<Node> cur,nx; static thread_local vector<u64> seen; size_t cap=1024; while(cap<(size_t)width*depth*5)cap*=2; if(seen.size()!=cap)seen.assign(cap,0); else fill(seen.begin(),seen.end(),0);
  auto fresh=[&](const Node&x){u64 h=x.b+1;for(int j=0;j<k;j++)h=h*64+x.p[j]; if(k>9){h=x.b+1;for(int j=0;j<k;j++){h=(h^x.p[j])*0x9E3779B97F4A7C15ull;h^=h>>32;}} u64 q=Top::mix(h)&(cap-1); while(seen[q]){if(seen[q]==h)return false;q=(q+1)&(cap-1);} seen[q]=h; return true;};
  fresh(r); cur.assign(1,r); int best=9999;
  for(int d=1;d<=depth;d++){ nx.clear();
    for(auto&x:cur)for(int j=0;j<A.nbc[x.b];j++){ int q=A.nb[x.b][j]; Node y=x; int t=-1; for(int z=0;z<k;z++)if(x.p[z]==q)t=z; if(t>=0)y.p[t]=x.b; y.b=q; if(!fresh(y))continue;
      for(int i=0;i<nv;i++){ const Stage&g=*G.S[i%G.s]; if(t>=0)y.ix[i]+=G.pw[i][t]*(G.cellid[i][x.b]-G.cellid[i][q]); if(g.m<=32)__builtin_prefetch(&g.t32[y.ix[i]]);else __builtin_prefetch(&g.t64[y.ix[i]]); } nx.push_back(y); }
    if(nx.empty())break; bnodes+=nx.size();
    for(auto&y:nx){ for(int i=0;i<nv;i++){ const Stage&g=*G.S[i%G.s]; int nb=((g.m<=32?(u64)g.t32[y.ix[i]]:g.t64[y.ix[i]])>>G.cellid[i][y.b])&1; y.v[i]=(((y.v[i]-1)>>1)&1)==nb?y.v[i]-1:y.v[i]+1; } score(y); }
    auto lt=[](const Node&a,const Node&b){return a.sc<b.sc;};
    if((int)nx.size()>width){nth_element(nx.begin(),nx.begin()+width,nx.end(),lt);nx.resize(width);} swap(cur,nx);
    int ne=min(evals,(int)cur.size()); partial_sort(cur.begin(),cur.begin()+ne,cur.end(),lt);
    for(int e=0;e<ne;e++){ const Node&x=cur[e]; Board z,zm;memset(&z,-1,sizeof z);z.b=x.b;for(int j=0;j<k;j++){z.pos[G.tl[j]]=x.p[j];z.at[x.p[j]]=G.tl[j];} zm=mirror(z);
      int mn=9999;for(int i=0;i<nv;i++)mn=min(mn,(int)x.v[i]); for(int i=0;i<nv;i++)if(x.v[i]<=mn+2){ bwalks++; int t=d+solve(i<G.s?z:zm,rng,G.wh[i%G.s]); if(t<best)best=t; if(t<=targetg){dep=d;return t;} } }
  } return best; }
struct Walk{ int len,end; unsigned char fwd[64],back[64]; };
#ifndef KK
#define KK 64
#endif
const int K=KK,KX=24;
// Extra chains whose first stage uses only A tiles, so one walk serves every B placement; the rest is an exact byte table.
struct Extra{ Stage F; vector<int> rest; int id[64],m=0,base; uint8_t*y=0; }; vector<Extra*> ex;
int mir(int c){return c%n*n+c/n;}
int main(int c,char**a){ CHECK(c==12); n=atoi(a[1]); auto fx=ints(a[2]),TA=ints(a[3]),TB=ints(a[6]); A.load(fx,TA,a[4],a[5]); auto fb=fx;fb.insert(fb.end(),TA.begin(),TA.end()); {const char*lb=getenv("LISTB"); if(lb)B.notable=true; B.load(fb,TB,a[7],a[8]);}
  if(getenv("CHAINS")){ ifstream f(getenv("CHAINS")); CHECK(f); string l; while(getline(f,l)){ vector<Stage*> ch; auto done=fx; stringstream ss(l); string x; while(getline(ss,x,';')){ vector<string> g; stringstream s2(x); string y; while(getline(s2,y,'|'))g.push_back(y); CHECK(g.size()==3);
        Stage*S=new Stage; auto T=ints(g[0].c_str()); S->load(done,T,g[1].c_str(),g[2].c_str()); done.insert(done.end(),T.begin(),T.end()); ch.push_back(S);} CHECK(done.size()==fx.size()+TA.size()+TB.size()); chains.push_back(ch);} }
  int target=atoi(a[9]),tries=atoi(a[10]); int minB=1<<30; bool sym=true; {auto z=fx;for(int&x:z)x=mir(x);sort(z.begin(),z.end());auto y=fx;sort(y.begin(),y.end());sym=z==y; z=TA;z.insert(z.end(),TB.begin(),TB.end());y=z;for(int&x:z)x=mir(x);sort(z.begin(),z.end());sort(y.begin(),y.end());sym&=z==y; for(int i=0;i<n*n;i++)sym&=B.w[i]==B.w[mir(i)]||B.id[i]<0;}
  if(getenv("EXTRA")){ ifstream f(getenv("EXTRA")); CHECK(f); string l; while(getline(f,l)){ vector<string> g; stringstream ss(l); string x; while(getline(ss,x,'|'))g.push_back(x); CHECK(g.size()==5);
      Extra*e=new Extra; auto T=ints(g[0].c_str()); e->F.load(fx,T,g[1].c_str(),g[2].c_str()); e->rest=ints(g[3].c_str()); for(int t:T)CHECK(find(TA.begin(),TA.end(),t)!=TA.end());
      for(int i=0;i<n*n;i++){e->id[i]=-1;if(find(fx.begin(),fx.end(),i)==fx.end()&&find(T.begin(),T.end(),i)==T.end())e->id[i]=e->m++;}
      {auto u=T;u.insert(u.end(),e->rest.begin(),e->rest.end());auto w=TA;w.insert(w.end(),TB.begin(),TB.end());sort(u.begin(),u.end());sort(w.begin(),w.end());CHECK(u==w);}
      u64 sz=e->m;for(size_t i=0;i<e->rest.size();i++)sz*=e->m; FILE*h=fopen(g[4].c_str(),"rb");CHECK(h);CHECK(fread(&e->base,4,1,h)==1);e->y=(uint8_t*)malloc(sz);CHECK(e->y&&fread(e->y,1,sz,h)==sz&&fgetc(h)==EOF);fclose(h);ex.push_back(e);} }
  symg=sym; targetg=target; beamsetup(); int bw=0,bd=0,be=0; if(getenv("BEAM"))CHECK(sscanf(getenv("BEAM"),"%d %d %d",&bw,&bd,&be)==3);
  if(getenv("LEFT")){ // only treat the complete states of an earlier left file: LEFT="file stride"
    char fn[300];int st;CHECK(sscanf(getenv("LEFT"),"%299s %d",fn,&st)==2); ifstream f(fn);CHECK(f);string l;vector<Board> L;int ln=0;
    while(getline(f,l)){auto x=ints(l.c_str());CHECK((int)x.size()==2+A.k+B.k); if(ln++%st)continue; Board y;memset(&y,-1,sizeof y);y.b=x[1];for(int i=0;i<A.k+B.k;i++){int t=i<A.k?A.tiles[i]:B.tiles[i-A.k];y.pos[t]=x[2+i];y.at[x[2+i]]=t;}L.push_back(y);}
    vector<int> was;{ifstream f2(fn);int l2=0;while(getline(f2,l))if(l2++%st==0)was.push_back(atoi(l.c_str()));} FILE*of=fopen(a[11],"w");CHECK(of);double t0=omp_get_wtime();int bad=0;vector<int> hist(600),dh(400);
    #pragma omp parallel for schedule(dynamic,1) reduction(+:bad)
    for(size_t i=0;i<L.size();i++){unsigned rng=i*77+5;int dep=0,v=beam(L[i],bw,bd,be,rng,dep);
      #pragma omp critical
      {v=min(v,was[i]);fprintf(of,"%d %d",v,L[i].b);for(int t:A.tiles)fprintf(of," %d",L[i].pos[t]);for(int t:B.tiles)fprintf(of," %d",L[i].pos[t]);fprintf(of,"\n");hist[min(v,599)]++; if(v<=target)dh[dep]++;} if(v>target)bad++;}
    fclose(of);printf("tested %zu, still above %d: %d, %.1f s, nodes %llu walks %llu\nresults:",L.size(),target,bad,omp_get_wtime()-t0,(unsigned long long)bnodes,(unsigned long long)bwalks); for(int i=0;i<600;i++)if(hist[i])printf(" %d:%d",i,hist[i]);
    printf("\ndepth of success, by tens:");for(int i=0;i<400;i+=10){int q=0;for(int j=i;j<i+10;j++)q+=dh[j];if(q)printf(" %d:%d",i,q);}puts("");return 0; }
  // bad B placements by empty cell
  struct BB{int v;unsigned char p[8];}; vector<BB> bad[64]; if(getenv("LISTB")){ // B states come from an earlier left file "best empty tiles..." (tile order in LISTORDER); every other B state is at most minB-1
      ifstream f(getenv("LISTB"));CHECK(f);string l;auto ord=ints(getenv("LISTORDER"));CHECK((int)ord.size()==B.k);vector<vector<int>> R;while(getline(f,l)){R.push_back(ints(l.c_str()));CHECK((int)R.back().size()==B.k+2);}
      topB.init(R.size()+1); for(auto&x:R){BB z;z.v=x[0];u64 key=0;for(int i=0;i<B.k;i++){int c=x[2+(find(ord.begin(),ord.end(),B.tiles[i])-ord.begin())];z.p[i]=c;CHECK(B.id[c]>=0);key=key*B.m+B.id[c];}key=key*64+B.id[x[1]];CHECK(key<(1ull<<54));topB.put(key,z.v);bad[x[1]].push_back(z);} minB=atoi(getenv("LISTMIN")); }
  else {FILE*f=fopen((B.pre+".top").c_str(),"rb");CHECK(f);fseek(f,0,SEEK_END);topB.init(ftell(f)/8);rewind(f);u64 r;while(fread(&r,8,1,f)==1){BB z;z.v=r&1023;r>>=10;topB.put(r,z.v);int e=B.cell[r&63];r>>=6;for(int i=B.k-1;i>=0;i--){z.p[i]=B.cell[r%B.m];r/=B.m;}bad[e].push_back(z);minB=min(minB,z.v);}fclose(f);}
  for(auto&v:bad)stable_sort(v.begin(),v.end(),[](const BB&x,const BB&y){return x.v>y.v;});
  vector<u64> hard;{FILE*f=fopen((A.pre+".top").c_str(),"rb");CHECK(f);fseek(f,0,SEEK_END);u64 sz=ftell(f)/8;rewind(f);hard.resize(sz);CHECK(fread(hard.data(),8,sz,f)==sz);fclose(f);}
  if(getenv("CHUNK")){size_t q,o;CHECK(sscanf(getenv("CHUNK"),"%zu/%zu",&o,&q)==2);size_t j=0;for(size_t i=o;i<hard.size();i+=q)hard[j++]=hard[i];hard.resize(j);printf("chunk %zu of %zu\n",o,q);}
  int hardmin=getenv("HARDMIN")?atoi(getenv("HARDMIN")):target+1; vector<int> fullb=getenv("FULLBLANK")?ints(getenv("FULLBLANK")):vector<int>(); // empty cells for which every B state above 540 is listed
  auto dflt=[&](int e){return minB-1-(B.notable?(e/n+e%n)&1:0)-(find(fullb.begin(),fullb.end(),e)!=fullb.end()?2:0);}; // unlisted B states cost at most this
  int hardmax=getenv("HARDMAX")?atoi(getenv("HARDMAX")):1023; // leave out values above this (they get their own run)
  auto onlyb=getenv("ONLYBLANK")?ints(getenv("ONLYBLANK")):vector<int>();
  hard.erase(remove_if(hard.begin(),hard.end(),[&](u64 r){return int(r&1023)>hardmax||(onlyb.size()&&find(onlyb.begin(),onlyb.end(),A.cell[r>>10&63])==onlyb.end());}),hard.end());
  hard.erase(remove_if(hard.begin(),hard.end(),[&](u64 r){return int(r&1023)<hardmin;}),hard.end());
  if(getenv("SAMPLE")){size_t q=atoi(getenv("SAMPLE")),j=0;for(size_t i=0;i<hard.size();i+=q)hard[j++]=hard[i];hard.resize(j);printf("SAMPLED one in %zu\n",q);}
  fprintf(stderr,"hard A states %zu, listed B states from value %d, mirror %d\n",hard.size(),minB,sym);
  bool closed=sym;for(int x:TA)closed&=find(TA.begin(),TA.end(),mir(x))!=TA.end(); for(int i=0;i<n*n;i++)closed&=A.w[i]==A.w[mir(i)];
  atomic<u64> ha(0),n1(0),nf(0),left(0),tr(0),done(0); FILE*lf=fopen(a[11],"w"); CHECK(lf); mutex mu; atomic<int> worst(0);
  #pragma omp parallel for schedule(dynamic,256)
  for(u64 h=0;h<hard.size();h++){ u64 r=hard[h];int v=r&1023;r>>=10; unsigned rng=h*2654435761u+7; Board X;memset(&X,-1,sizeof X);X.b=A.cell[r&63];r>>=6;for(int i=A.k-1;i>=0;i--){int p=A.cell[r%A.m];r/=A.m;X.pos[A.tiles[i]]=p;X.at[p]=A.tiles[i];}
    if(h%2000000==0)fprintf(stderr,"at %zu: listed %llu second look %llu left %llu\n",(size_t)h,(unsigned long long)n1,(unsigned long long)nf,(unsigned long long)left);
    Board S=X;
    if(closed){ bool skip=false; for(int i=0;i<A.k;i++){int p=S.pos[A.tiles[i]],q=mir(S.pos[mir(A.tiles[i])]); if(p!=q){skip=q<p;goto dec;}} skip=mir(S.b)<S.b; dec: if(skip)continue; }
    ha++; Walk W[K]; int have=0;
    auto more=[&](){ Walk&w=W[have]; X=S; vector<int> seq; int pre=have<6?0:(have-6)%8+1;
      for(int s=0;s<pre;s++){int e=A.nbc[X.b];X.go(A.nb[X.b][((rng=rng*1664525u+1013904223u)>>16)%e]);seq.push_back(X.b);}
      int l=down(A,X,rng,&seq); CHECK(A.home(X.pos)); if(!pre)CHECK(l+A.w[X.b]==v); w.len=pre+l;w.end=X.b; CHECK((int)seq.size()==w.len);
      for(int i=0;i<n*n;i++)w.back[i]=i; int b=S.b;for(int q:seq){w.back[b]=w.back[q];b=q;} w.back[b]=S.b; for(int i=0;i<n*n;i++)w.fwd[w.back[i]]=i; have++; };
    auto listed=[&](const Walk&w)->size_t{ if(target-w.len<dflt(w.end))return ~0ull; auto&L=bad[w.end]; return partition_point(L.begin(),L.end(),[&](const BB&y){return y.v>target-w.len;})-L.begin(); };
    int bj=0; size_t bestc=~0ull; for(int z=0;z<6;z++){more();size_t q=listed(W[z]);if(q<bestc){bestc=q;bj=z;}if(!q)break;}
    if(getenv("SHOWENDS")){ vector<int> c(64,0); while(have<K)more(); for(int i=0;i<have;i++)if(W[i].len+A.w[W[i].end]==v)c[W[i].end]++; lock_guard<mutex>g(mu); printf("value %d empty %d tiles",v,S.b);for(int t:A.tiles)printf(" %d",S.pos[t]);printf(" ends:");for(int i=0;i<64;i++)if(c[i])printf(" %d(%d)",i,c[i]);puts("");continue; }
    if(bestc==~0ull)DIE("B list too short\n");
    const Walk BW=W[bj]; if(!bestc)continue; vector<Walk> XW(ex.size()*KX); vector<int> hx(ex.size(),0);
    for(size_t i=0;i<bestc;i++){ const BB&z=bad[BW.end][i]; unsigned char sp[8]; for(int j=0;j<B.k;j++)sp[j]=BW.back[z.p[j]];
      n1++; bool okk=false;
      for(int j=0;j<KX&&!okk;j++)for(size_t e=0;e<ex.size()&&!okk;e++){ Extra&E=*ex[e]; if(j==hx[e]){ Walk&w=XW[e*KX+j]; X=S; vector<int> seq; int pre=j<8?0:(j-8)%6+1;
            for(int s=0;s<pre;s++){int f=E.F.nbc[X.b];X.go(E.F.nb[X.b][((rng=rng*1664525u+1013904223u)>>16)%f]);seq.push_back(X.b);}
            w.len=pre+down(E.F,X,rng,&seq); CHECK(E.F.home(X.pos)); w.end=X.b; for(int q=0;q<n*n;q++)w.back[q]=q; int b=S.b;for(int q:seq){w.back[b]=w.back[q];b=q;} w.back[b]=S.b; for(int q=0;q<n*n;q++)w.fwd[w.back[q]]=q; hx[e]++; }
          const Walk&w=XW[e*KX+j]; u64 key=0; for(int t:E.rest){int c0=S.pos[t]; if(c0<0)for(int q=0;q<B.k;q++)if(B.tiles[q]==t)c0=sp[q]; int y=E.id[w.fwd[c0]]; CHECK(y>=0); key=key*E.m+y;}
          if(E.y[key*E.m+E.id[w.end]]+E.base+w.len<=target)okk=true; }
      for(int j=0;j<K&&!okk;j++){ if(j==have)more(); const Walk&w=W[j]; if(j==bj)continue;
        u64 key=0;for(int q=0;q<B.k;q++)key=key*B.m+B.id[w.fwd[sp[q]]]; key=key*64+B.id[w.end]; int g=topB.get(key); if((g<0?dflt(w.end):g)<=target-w.len)okk=true; }
      if(okk)continue;
      if(B.notable&&getenv("CRIT")){ lock_guard<mutex>g(mu); static FILE*cf=fopen(getenv("CRIT"),"w"); for(int j=0;j<40&&j<have;j++){u64 key=0;for(int q=0;q<B.k;q++)key=key*B.m+B.id[W[j].fwd[sp[q]]];key=key*64+B.id[W[j].end];int g=topB.get(key);if(g<0)continue;fprintf(cf,"%d %d",g,W[j].end);for(int q=0;q<B.k;q++)fprintf(cf," %d",W[j].fwd[sp[q]]);fprintf(cf,"\n");} fflush(cf); }
      Board Y=S; for(int j=0;j<B.k;j++){int p=sp[j];CHECK(Y.at[p]<0&&p!=Y.b);Y.at[p]=B.tiles[j];Y.pos[B.tiles[j]]=p;}
      nf++; Board M=Y; if(sym){memset(&M,-1,sizeof M);M.b=mir(Y.b);for(int q=0;q<n*n;q++)if(Y.at[q]>=0){M.at[mir(q)]=mir(Y.at[q]);M.pos[mir(Y.at[q])]=mir(q);}}
      int best=1<<30; int nc=(int)chains.size()+1; for(int t=0;t<tries&&best>target;t++){ // every order, both ways round, then again with other ties and small detours
        int q=(t+(nc>1?2:0))%(2*nc),o=q/2-1; Board Z=(sym&&!(q&1))?M:Y; int pre=t/(2*nc)<2?0:(t/(2*nc)-2)%10+1;
        for(int s=0;s<pre;s++){int e=A.nbc[Z.b];Z.go(A.nb[Z.b][((rng=rng*1664525u+1013904223u)>>16)%e]);}
        {int y=pre+solve(Z,rng,o);if(y<best)best=y;if(y<=target)win[t<2*nc?q:63]++;}tr++; }
      if(best>target&&bw){for(int st=0;st<3&&best>target;st++){int dep=0;static const int BW[3]={20,100,3000},BD[3]={60,100,120},BE[3]={20,40,100};best=min(best,beam(Y,BW[st],BD[st],BE[st],rng,dep));if(best<=target)bwin[st]++;}}
      if(best>target){left++;lock_guard<mutex>g(mu);fprintf(lf,"%d %d",best,Y.b);for(int t:A.tiles)fprintf(lf," %d",Y.pos[t]);for(int t:B.tiles)fprintf(lf," %d",Y.pos[t]);fprintf(lf,"\n");}
    }}
  if(bw)printf("cleared by beam search of width 20, 100, 3000: %llu %llu %llu\n",(unsigned long long)bwin[0],(unsigned long long)bwin[1],(unsigned long long)bwin[2]); fclose(lf); printf("cleared by order (plain, mirrored; first is A then B), last = repeats:");for(int i=0;i<(int)chains.size()*2+2;i++)printf(" %llu",(unsigned long long)win[i]);printf(" | %llu\n",(unsigned long long)win[63]); printf("target %d: hard A states %zu (%llu after mirror), complete states carried back %llu, not cleared by other walks of the same order %llu, walks tried %llu, LEFT %llu\n",target,hard.size(),(unsigned long long)ha,(unsigned long long)n1,(unsigned long long)nf,(unsigned long long)tr,(unsigned long long)left);
}
