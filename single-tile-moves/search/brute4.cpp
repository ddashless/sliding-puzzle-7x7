// Separate check, sharing no code with pair2.cpp: exact worst total for 7 tiles + empty cell on the 4x4, plain breadth-first search.
// Tiles for cells 0,1,2,3,4,8,12. Rest (3x3) costs at most 32 (empty cell on an even cell) or 31. Prints states per level; writes states above T.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <sys/mman.h>
using namespace std;typedef uint32_t u32;
int main(int c,char**v){int T=atoi(v[1]);const int goal[7]={0,1,2,3,4,8,12};uint8_t*seen=(uint8_t*)mmap(0,1ull<<32,3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0);
  vector<u32> cur,nxt;u32 g=0;for(int i=0;i<7;i++)g|=(u32)goal[i]<<(4*i);bool used[16]={};for(int x:goal)used[x]=true;FILE*o=fopen("brute4.txt","w");unsigned long tot=0;
  for(int lev=31;;lev++){if(lev<=32)for(int b=0;b<16;b++)if(!used[b]&&(32-(b/4+b%4)%2)==lev){u32 s=g|(u32)b<<28;if(!seen[s]){seen[s]=1;cur.push_back(s);}}
    if(cur.empty())break;tot+=cur.size();printf("%d:%zu ",lev,cur.size());nxt.clear();
    for(u32 s:cur){int b=s>>28;if(lev>T){fprintf(o,"%d",b);for(int i=0;i<7;i++)fprintf(o," %d:%d",goal[i],s>>(4*i)&15);fprintf(o,"\n");}
      for(int d=0;d<4;d++){int r=b/4+(d==0)-(d==1),k=b%4+(d==2)-(d==3);if(r<0||r>3||k<0||k>3)continue;int q=4*r+k;u32 t=(s&0x0fffffffu)|(u32)q<<28;for(int i=0;i<7;i++)if((int)(s>>(4*i)&15)==q)t=(t&~(15u<<(4*i)))|(u32)b<<(4*i);if(!seen[t]){seen[t]=1;nxt.push_back(t);}}}
    cur.swap(nxt);}
  printf("\nstates %lu\n",tot);}
