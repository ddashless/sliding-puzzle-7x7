// ./six n base stages...   each stage is a comma list of goal cells, first solved first; base = bound for the (n-1)x(n-1) rest with the empty cell in its corner
#include "stage.h"
int main(int c,char**v){int n=atoi(v[1]),base=atoi(v[2]);vector<vector<int>> st;for(int i=3;i<c;i++){vector<int> g;stringstream s(v[i]);string t;while(getline(s,t,','))g.push_back(stoi(t));st.push_back(g);}
  u64 full=(1ull<<n*n)-1;vector<u64> fr{full};for(auto&g:st){u64 m=fr.back();for(int x:g)m&=~(1ull<<x);fr.push_back(m);}
  vector<int> off(n*n,-1);for(int b=0;b<n*n;b++)if(fr.back()>>b&1)off[b]=((b/n+b%n)&1)?base-1:base; // final empty cell (n-1,n-1) has even colour
  for(int i=st.size()-1;i>=0;i--){Stage S;bool ok=S.run(n,fr[i],st[i],off);printf("stage %s: total so far %d%s %.0fs |",v[3+i],S.maxl,ok?"":" INCOMPLETE",S.secs);off=S.res;if(!ok){puts("");return 0;}}
  printf(" worst by empty cell:");for(int b=0;b<n*n;b++)printf("%s%d",b%n?" ":" / ",off[b]);puts("");}
