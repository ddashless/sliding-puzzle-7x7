#include "stage.h"
// level counts for one stage: ./hist n walls goal   (offset 0 or 1 by colour of the final empty cell)
int main(int c,char**v){int n=atoi(v[1]);auto L=[](string a){vector<int> g;stringstream s(a);string t;while(getline(s,t,','))if(t!="-")g.push_back(stoi(t));return g;};auto w=L(v[2]),g=L(v[3]);u64 fr=(1ull<<n*n)-1;for(int x:w)fr&=~(1ull<<x);u64 rest=fr;for(int x:g)rest&=~(1ull<<x);vector<int> off(n*n,-1);for(int b=0;b<n*n;b++)if(rest>>b&1)off[b]=(b/n+b%n)&1;
 Stage S;S.run(n,fr,g,off);printf("n%d walls %s goal %s max %d states %lu:",n,v[2],v[3],S.maxl,S.states);for(u64 h:S.hist)printf(" %lu",h);puts("");}
