#include "stage.h"
int main(){ // checks against known values: 3x3 puzzle 31, and the 2016 stage maxima 6x6 left column 89, 7x7 {1,2,3} 84, {4..7} 101
  auto show=[](const char*s,int n,u64 fr,vector<int> g){Stage S;u64 rest=fr;for(int c:g)rest&=~(1ull<<c);vector<int> off(n*n,-1);
    // offset 0/1 by colour would mix levels: run once per colour of the final empty cell is not needed for a plain maximum over "any empty cell": use 0 for one colour and 1 for the other, minus 1 slack
    int best=1<<30;(void)best;for(int b=0;b<n*n;b++)if(rest>>b&1)off[b]=(b/n+b%n)&1;bool ok=S.run(n,fr,g,off);printf("%s: max %d complete %d states %lu %.1fs\n",s,S.maxl,ok,S.states,S.secs);fflush(stdout);};
  {Stage S;vector<int> off(9,-1);off[8]=0;vector<int> g;for(int i=0;i<8;i++)g.push_back(i);bool ok=S.run(3,511,g,off);printf("3x3: max %d states %lu (half of 9! = 181440) all %d\n",S.maxl,S.states,ok);}
  auto full=[](int n){return (1ull<<n*n)-1;};
  show("7x7 {1,2,3}",7,full(7),{0,1,2});show("7x7 {4..7} after {1,2,3}",7,full(7)&~7ull,{3,4,5,6});
  show("6x6 left column after row",6,full(6)&~63ull,{6,12,18,24,30});
}
