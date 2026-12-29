// Exact one-stage solver for (n x n) sliding puzzles, single-tile moves.
// usage: stage n "fixed cells" "tiles" weightfile|zero|corner
// Fixed cells are walls (already solved). State = cells of the listed tiles + empty cell.
// Goal = every listed tile home; the empty cell may end at any other open cell b, at extra cost weight(b).
// Optional: outprefix threshold. Writes outprefix.bit (one bit per state, (value/2)&1, enough to walk down
// optimally because the parity of the value is known) and outprefix.top (every state with value >= threshold).
// Prints the number of states per value, and per empty cell the largest value over all placements.
// One word per placement, one bit per empty cell. Values are exact (layered search from the goals).
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <map>
#include <algorithm>
#include <omp.h>
using namespace std; typedef uint64_t u64;
#define DIE(...) do{fprintf(stderr,__VA_ARGS__);exit(1);}while(0)
static vector<int> ints(const char*s){vector<int>v;stringstream ss(s);int x;while(ss>>x)v.push_back(x);return v;}
int n,m,k; vector<int> tiles; int id[64],cell[64]; int nbc[64],nb[64][4]; u64 colour[2];
vector<pair<int,u64>> up; // shift, source mask (towards higher index)
int w[64]; string dump; int thr; bool bytes; // bytes: also write outprefix.byte, value-(smallest value) for each state (index placement*m+empty)
template<class W> void run(){
  u64 size=1; vector<u64> pw(k); for(int i=k-1;i>=0;i--){pw[i]=size;size*=m;}
  W*F=(W*)calloc(size,sizeof(W)),*V=(W*)calloc(size,sizeof(W)); if(!F||!V)DIE("memory\n");
  W*D=0; FILE*top=0; if(dump.size()){D=(W*)calloc(size,sizeof(W));top=fopen((dump+".top").c_str(),"wb");if(!D||!top)DIE("dump\n");}
  uint8_t*Y=0; if(bytes){Y=(uint8_t*)malloc(size*m);if(!Y)DIE("memory\n");for(u64 i=0;i<size*m;i+=4096)Y[i]=0;} int t00=0;
  u64 goal=0,gocc=0; for(int i=0;i<k;i++){goal+=pw[i]*id[tiles[i]];gocc|=1ull<<id[tiles[i]];}
  u64 full=m==64?~0ull:(1ull<<m)-1; int t=1<<30,wmax=0,last[64]; fill(last,last+64,-1);
  for(int b=0;b<m;b++)if(!(gocc>>b&1)&&w[b]>=0){t=min(t,w[b]);wmax=max(wmax,w[b]);}
  int c0=-1; for(int b=0;b<m;b++)if(!(gocc>>b&1)&&w[b]>=0){int c=((colour[1]>>b&1)+w[b]-t)&1; if(c0<0)c0=c; if(c!=c0)DIE("weights break parity\n");}
  t00=t; u64 total=0,expect=1; for(int i=0;i<=k;i++)expect*=m-i;
  u64 outer=size/pw[1>k-1?0:1]; if(k==1)outer=m; // first two tiles are the parallel loop
  int split=k>=2?2:1; u64 inner=size/outer;
  for(int s=0;;s++,t++){ // compute the states of value t; their empty cell has colour tc
    int tc=(c0+s)&1; u64 tm=colour[tc]&full, inj=0; for(int b=0;b<m;b++)if(!(gocc>>b&1)&&w[b]==t)inj|=1ull<<b;
    u64 cnt=0,seen=0;
    #pragma omp parallel for schedule(dynamic,1) reduction(+:cnt) reduction(|:seen)
    for(u64 o=0;o<outer;o++){
      int p[16]; {u64 x=o;for(int i=split-1;i>=0;i--){p[i]=x%m;x/=m;}} for(int i=split;i<k;i++)p[i]=0;
      u64 oc0=0;bool bad=false;for(int i=0;i<split;i++){if(oc0>>p[i]&1)bad=true;oc0|=1ull<<p[i];} if(bad)continue;
      for(u64 r=0;r<inner;r++){
        if(r){int i=k-1;while(++p[i]==m){p[i]=0;i--;}}
        u64 occ=oc0;for(int i=split;i<k;i++){u64 q=1ull<<p[i];if(occ&q){occ=0;break;}occ|=q;} if(!occ)continue;
        u64 x=o*inner+r, f=__atomic_load_n(F+x,__ATOMIC_RELAXED), need=~occ&tm&~(u64)V[x], nw=0;
        if(need){
          u64 src=f&~tm;
          if(src)for(auto&s:up)nw|=(src&s.second)<<s.first|((src>>s.first)&s.second);
          for(int i=0;i<k;i++){int q=p[i]; if(tm>>q&1)continue; // tile i sits where the empty cell was one move earlier
            for(int j=0;j<nbc[q];j++){int b=nb[q][j]; if(need>>b&1) nw|=((u64)__atomic_load_n(F+(x+((int64_t)b-q)*(int64_t)pw[i]),__ATOMIC_RELAXED)>>q&1)<<b;}}
          if(x==goal)nw|=inj;
          nw&=need;
          if(nw&&Y){if(t-t00>255)DIE("byte range\n");for(u64 y=nw;y;y&=y-1)Y[x*m+__builtin_ctzll(y)]=t-t00;}
          if(nw&&D){if(t>>1&1)D[x]|=(W)nw; if(t>=thr){u64 rec[256];int c=0;for(u64 y=nw;y;y&=y-1)rec[c++]=(x*64+__builtin_ctzll(y))*1024+t;
            fwrite(rec,8,c,top);}}
          if(nw){V[x]|=(W)nw;cnt+=__builtin_popcountll(nw);seen|=nw;}
        }
        u64 g=(f&~tm)|nw; if(g!=f)__atomic_store_n(F+x,(W)g,__ATOMIC_RELAXED);
      }}
    total+=cnt; for(int b=0;b<m;b++)if(seen>>b&1)last[b]=t;
    printf("value %d states %llu\n",t,(unsigned long long)cnt);fflush(stdout);
    if(!cnt&&t>=wmax)break; }
  if(Y){FILE*f=fopen((dump+".byte").c_str(),"wb");if(!f||fwrite(&t00,4,1,f)!=1||fwrite(Y,1,size*m,f)!=size*m||fclose(f))DIE("write failed\n");}
  if(D){fclose(top);FILE*f=fopen((dump+".bit").c_str(),"wb");if(!f||fwrite(D,sizeof(W),size,f)!=size||fclose(f))DIE("write failed\n");}
  printf("total %llu expected %llu %s\n",(unsigned long long)total,(unsigned long long)expect,total==expect?"ALL REACHED":"NOT ALL REACHED");
  int mx=0;for(int b=0;b<m;b++)mx=max(mx,last[b]); printf("MAX %d\n",mx);
  for(int b=0;b<m;b++)printf("W %d %d\n",cell[b],last[b]);
}
int main(int c,char**a){ if(c<5)DIE("args\n"); n=atoi(a[1]); auto fx=ints(a[2]);tiles=ints(a[3]);k=tiles.size();
  for(int i=0;i<n*n;i++)id[i]=-1; for(int i=0;i<n*n;i++)if(find(fx.begin(),fx.end(),i)==fx.end()){id[i]=m;cell[m++]=i;}
  for(int x:tiles)if(id[x]<0)DIE("tile is fixed\n");
  map<int,u64> sh; for(int i=0;i<m;i++){int r=cell[i]/n,q=cell[i]%n; colour[(r+q)&1]|=1ull<<i;
    auto add=[&](int R,int Q){if(R<0||Q<0||R>=n||Q>=n||id[R*n+Q]<0)return;int j=id[R*n+Q];nb[i][nbc[i]++]=j;if(j>i)sh[j-i]|=1ull<<i;};
    add(r-1,q);add(r+1,q);add(r,q-1);add(r,q+1);} for(auto&s:sh)up.push_back(s);
  string mode=a[4]; if(c>6){dump=a[5];thr=atoi(a[6]);bytes=c>7;} for(int i=0;i<m;i++)w[i]=mode=="zero"?((cell[i]/n+cell[i]%n)&1):-1; // zero is parity-shifted: see README
  if(mode=="corner")w[id[n*n-1]]=0;
  else if(mode!="zero"){ifstream f(mode);if(!f)DIE("no weights\n");string l;while(getline(f,l)){int x,y;if(sscanf(l.c_str(),"W %d %d",&x,&y)==2){if(id[x]<0)DIE("weight on wall\n");w[id[x]]=y;}}}
  if(m<=32)run<uint32_t>();else run<uint64_t>(); }
