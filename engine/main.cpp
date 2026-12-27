// Small native test bench: society_bench "profile=balanced;seed=1" years
#include "sim.hpp"
#include <chrono>
using namespace soc;
int main(int c,char**v){Sim s;string p=c>1?v[1]:"balanced";s.profile=p;s.seed=c>2?atoi(v[2]):1;s.N0=c>3?atoi(v[3]):5000;int yrs=c>4?atoi(v[4]):40;for(int i=5;i+1<c;i+=2)s.set(v[i],atof(v[i+1]));auto t=std::chrono::steady_clock::now();s.init();for(int i=5;i+1<c;i+=2)s.set(v[i],atof(v[i+1]));s.burn(12);
 vector<int> yy;for(int y=0;y<=yrs;y++){if(y)s.step(360);}int st=max(1,yrs/8);printf("%-20s","metric");for(int y=0;y<=yrs;y+=st)printf("%9d",y);printf("\n");for(int i=0;i<NMET;i++){printf("%-20s",METREG[i].name);for(int y=0;y<=yrs;y+=st){double a=0;int n=0;for(int k=max(0,y*12-5);k<=y*12+6&&k<(int)s.hist.size();k++){a+=s.hist[k][i];n++;}printf("%9.4g",a/max(1,n));}printf("\n");}
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();printf("balance error / GDP: %.3g   time %.0f ms   P %zu F %zu B %zu\n",s.checkBalance()/(s.GDPm*12),ms,s.P.size(),s.F.size(),s.B.size());
 size_t n=s.news.size();for(size_t i=n>12?n-12:0;i<n;i++)printf("%s  %s\n",s.dateOf(s.news[i].day).c_str(),s.news[i].text.c_str());}
