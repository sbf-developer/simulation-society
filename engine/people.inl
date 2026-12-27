// Genetics, households, life course, health, schooling, epidemics. Included inside struct Sim.
static const char*firstName(int sex,uint32_t k){static const char*F0[]={"Adam","Bram","Carl","Dario","Emil","Farid","Gustav","Hugo","Ivan","Jonas","Kofi","Liam","Mateo","Nils","Omar","Pavel","Quinn","Rafael","Samir","Tomas","Ugo","Viktor","Wei","Yusuf","Zane","Anton","Benno","Cyrus","Diego","Elias"};static const char*F1[]={"Alma","Bianca","Clara","Dina","Elena","Freja","Greta","Hana","Ines","Julia","Kaya","Lea","Mina","Nora","Olga","Petra","Rosa","Sara","Tala","Uma","Vera","Wanda","Xenia","Yara","Zoe","Aisha","Britt","Carmen","Dahlia","Edith"};return sex?F1[k%30]:F0[k%30];}
static const char*lastName(uint32_t k){static const char*L[]={"Aalto","Berg","Castro","Dahl","Eriksen","Falk","Garcia","Holm","Ibsen","Jansen","Kowal","Lund","Moreau","Novak","Okafor","Petrov","Quist","Rossi","Sato","Thorne","Usman","Vogel","Weber","Xu","Yilmaz","Zeller","Amari","Brandt","Costa","Dorsey","Engel","Fischer","Grau","Haas","Iqbal","Juhl","Keller","Lang","Meyer","Nair"};return L[k%40];}
string nameOf(int id)const{const Person&p=P[id];int r=id;for(int k=0;k<12&&P[r].father>=0;k++)r=P[r].father;return string(firstName(p.sex,(uint32_t)mix(seed+id*31)))+" "+lastName((uint32_t)mix(seed*3+r*17+5));}

int newPerson(int mother,int father,int born,int sex){Person p;p.mother=mother;p.father=father;p.born=born;p.sex=(uint8_t)sex;int id=(int)P.size();uint64_t s=mix(seed*31+(uint64_t)id*977);Rng r;r.s=s;
 double h2=par.heritability;for(int k=0;k<NTR;k++){double g;if(mother>=0){double fg=father>=0?P[father].g[k]:0;g=.5*(P[mother].g[k]+fg)+std::sqrt(.5)*r.n();}else g=r.n();p.g[k]=(float)g;double hh=k==COG?min(1.0,h2+.12):h2;p.t[k]=(float)(std::sqrt(hh)*g+std::sqrt(1-hh)*r.n());}
 if(sex){p.t[RISK]-=.2f;p.t[ALTR]+=.1f;p.t[AGRE]+=.2f;p.t[NEUR]+=.2f;} // Falk et al. 2018 and Big Five sex differences (small)
 p.wageNoise=(float)(par.wage_shock_sd*r.n());if(mother>=0&&P[mother].parentEarn>=0)p.wageNoise+=0;p.culture=mother>=0?P[mother].culture:0;p.trust=(float)clamp(.5+.12*p.t[AGRE]+.05*r.n(),0,1);p.happy=6.5;P.push_back(p);return id;}

int newHousehold(int town){Household h;h.town=town;H.push_back(h);return (int)H.size()-1;}
void leaveHH(int pid){int hh=P[pid].hh;if(hh<0)return;auto&m=H[hh].mem;for(size_t i=0;i<m.size();i++)if(m[i]==pid){m.erase(m.begin()+i);break;}P[pid].hh=-1;if(m.empty())dissolve(hh,-1);}
void joinHH(int pid,int hh){leaveHH(pid);P[pid].hh=hh;H[hh].mem.push_back(pid);P[pid].town=H[hh].town;}
int splitOff(int pid){int o=P[pid].hh;int n=newHousehold(P[pid].town);double ad=0;for(int m:H[o].mem)ad+=age(P[m])>=18;double sh=age(P[pid])<25&&ad>1?.08:1/max(1.0,ad);double c=max(0.0,H[o].cash)*sh;H[o].cash-=c;H[n].cash+=c;bool par_=P[pid].partner>=0||ad<=2;double s=H[o].shares*(par_&&age(P[pid])>28?sh:0);H[o].shares-=s;H[n].shares+=s;H[n].perm=max(H[o].perm*.35,1.0);
 joinHH(pid,n);return n;}
void dissolve(int hh,int heirsOf){Household&h=H[hh];if(!h.alive)return;h.alive=false;if(h.dwelling>=0){D[h.dwelling].hh=-1;h.dwelling=-1;}
 vector<int> heirs;if(heirsOf>=0){for(int i=(int)P.size()-1;i>=0;i--)if(P[i].alive&&(P[i].mother==heirsOf||P[i].father==heirsOf)&&P[i].hh>=0&&H[P[i].hh].alive&&P[i].hh!=hh)heirs.push_back(P[i].hh);}
 for(double*l:{&h.mortgage,&h.loan}){double r=min(*l,max(0.0,h.cash));h.cash-=r;*l-=r;}
 double owe=h.mortgage+h.loan;if(owe>0){bool prop=false;for(auto&d:D)if(d.owner==hh)prop=true;
  if(prop&&!heirs.empty())H[heirs[0]].mortgage+=owe; // heirs take the house with the debt on it
  else{for(auto&d:D)if(d.owner==hh&&owe>0){double pay=min(valueOf(d),owe);govB+=pay;owe-=pay;d.owner=-1;}bankE-=owe;} // the state buys the house; the bank loses the rest
  h.mortgage=h.loan=0;}
 if(h.cash<0){bankE+=h.cash;h.cash=0;}
 double t=h.cash*pol.inheritance_tax*evade();h.cash-=t;tax(govSink,t);fl.taxOther+=t;
 if(heirs.empty()){tax(govSink,h.cash);h.cash=0;int r=-1;for(int k=0;k<200&&r<0;k++){int c=rng.i((int)H.size());if(H[c].alive&&!H[c].mem.empty())r=c;}for(auto&d:D)if(d.owner==hh)d.owner=-1;for(auto&f:F)if(f.owner==hh)f.owner=r;if(r>=0)H[r].shares+=h.shares;h.shares=0;return;}
 double each=h.cash/heirs.size(),se=h.shares/heirs.size();for(int x:heirs){H[x].cash+=each;H[x].shares+=se;if(!H[x].mem.empty()&&each>avgWage)log(H[x].mem[0],E_INHERIT);}h.cash=0;h.shares=0;size_t k=0;for(auto&d:D)if(d.owner==hh)d.owner=heirs[k++%heirs.size()];for(auto&f:F)if(f.owner==hh)f.owner=heirs[k++%heirs.size()];}
void kill(int pid,bool infDeath=false){Person&p=P[pid];if(!p.alive)return;leaveJob(pid);p.alive=false;p.died=day;p.inf=0;log(pid,E_DIED);if(infDeath)dayDeaths++;else fl.deaths++;int ab=min(21,(int)(age(p)/5));dthA[p.sex][ab]+=1;int hh=p.hh;if(p.partner>=0){log(p.partner,E_BEREAVED,pid);P[p.partner].partner=-1;P[p.partner].stress=min(1.f,P[p.partner].stress+.3f);}
 auto&m=H[hh].mem;for(size_t i=0;i<m.size();i++)if(m[i]==pid){m.erase(m.begin()+i);break;}
 bool adult=false;for(int x:m)if(age(P[x])>=18)adult=true;if(!m.empty()&&!adult){ // orphans move to relatives or a foster family
  int to=-1;for(int x:m)for(int g:{P[x].father,P[x].mother})if(g>=0&&P[g].alive&&P[g].prisonM==0)to=P[g].hh;for(int k=0;k<300&&to<0;k++){int c=rng.i((int)H.size());if(H[c].alive&&c!=hh&&H[c].mem.size()>=2&&H[c].mem.size()<5&&age(P[H[c].mem[0]])>25&&age(P[H[c].mem[0]])<60)to=c;}if(to>=0){auto cp=m;for(int x:cp){auto&mm=H[hh].mem;for(size_t i=0;i<mm.size();i++)if(mm[i]==x){mm.erase(mm.begin()+i);break;}P[x].hh=to;H[to].mem.push_back(x);P[x].town=H[to].town;}}}
 if(H[hh].mem.empty())dissolve(hh,pid);}

vector<int> richList(){vector<int> r;for(int i=0;i<(int)H.size();i++)if(H[i].alive)r.push_back(i);std::sort(r.begin(),r.end(),[&](int a,int b){double x=H[a].cash,y=H[b].cash;return x!=y?x>y:a<b;});r.resize(max((size_t)1,r.size()/7));return r;}

void populate(){
 W0=3000*devLevel;double dec=devLevel<.5?.022:.003;vector<int> kidsAge;vector<int> ad[2];
 double cw[100],cs=0;for(int a=0;a<100;a++){double S=std::exp(-(4.2e-5/par.gompertz_slope)*(std::exp(par.gompertz_slope*a)-1));cs+=std::exp(-dec*a)*S;cw[a]=cs;}
 vector<int> ages;for(int i=0;i<N0;i++){double u=rng.u()*cs;int a=0;while(a<99&&cw[a]<u)a++;ages.push_back(a);}
 for(int a:ages)if(a<20)kidsAge.push_back(a);else{int s=rng.i(2);int id=newPerson(-1,-1,day-a*360-rng.i(360),s);ad[s].push_back(id);}
 vector<int> tsel;{double sh=0;for(int k=0;k<nTowns;k++)sh+=1.0/(k+1);for(int k=0;k<nTowns;k++)for(int q=0;q<(int)(1000/(k+1.0)/sh);q++)tsel.push_back(k);}
 for(auto&v:ad)std::sort(v.begin(),v.end(),[&](int a,int b){return P[a].born+900*Uc(a,30)<P[b].born+900*Uc(b,30);});
 for(int s=0;s<2;s++)for(int id:ad[s]){Person&p=P[id];double a=age(p);double e=(devLevel<.5?7.5:13.4)-.018*max(0.0,a-30)*(devLevel<.5?2:1)+1.35*p.t[COG]+.45*p.t[CONS]+1.5*rng.n();p.edu=(float)clamp(std::round(e),devLevel<.5?0:8,20);if(a<24)p.edu=min(p.edu,(float)(a-6));p.exper=(float)max(0.0,a-max(16.0,p.edu+6.0)-(s?3:0));if(Uc(id,31)<minorityShare)p.culture=1;p.careerWage=(float)clamp(.6+.12*(p.edu-10),.4,2);p.earnAvg=p.careerWage;p.ideoE=(float)clamp(.33*rng.n()+.08*p.t[COG]-.10*p.t[ALTR],-1,1);p.ideoS=(float)clamp(-.16*p.t[OPEN]+.10*p.t[CONS]-.03*(p.edu-12)+.006*(a-45)+.28*rng.n(),-1,1);p.skill=(float)skillOf(p);
  if(a>60&&rng.u()<.3)p.chronic=true;p.health=(float)clamp(1-.004*a-(p.chronic?.15:0)+.05*rng.n(),.2,1);}
 // couples: assortative on age order, then households
 size_t j=0;for(size_t i=0;i<ad[0].size();i++){int m=ad[0][i];if(P[m].partner>=0)continue;double a=age(P[m]);double pr=a<24?.25:a<30?.55:a<75?.72:.6;if(rng.u()>pr)continue;double bv=-1e9;int bw=-1;while(j<ad[1].size()&&P[ad[1][j]].born<P[m].born-1500)j++;for(size_t k=j;k<min(ad[1].size(),j+60);k++){int w=ad[1][k];if(P[w].partner>=0)continue;double v=-std::fabs(P[w].born-P[m].born-700)/900.0-par.assortative_mating*std::fabs(P[w].edu-P[m].edu)*.8-(P[w].culture!=P[m].culture?2:0)+rng.n()*.5;if(v>bv){bv=v;bw=w;}}if(bw>=0&&bv>-6){P[m].partner=bw;P[bw].partner=m;}}
 vector<int> moms;for(int s=0;s<2;s++)for(int id:ad[s]){if(P[id].hh>=0)continue;int t=tsel[rng.i((int)tsel.size())];int h=newHousehold(t);P[id].hh=h;P[id].town=t;H[h].mem.push_back(id);int q=P[id].partner;if(q>=0){P[q].hh=h;P[q].town=t;H[h].mem.push_back(q);}}
 for(int id:ad[1])if(age(P[id])<62)moms.push_back(id);
 for(int a:kidsAge){int bm=-1;double bv=-1e9;for(int k=0;k<25;k++){int w=moms[rng.i((int)moms.size())];double ma=age(P[w])-a;if(ma<18||ma>43)continue;double v=-std::fabs(ma-29.5)/8-1.0*max(0,(int)P[w].parity-1)+(P[w].partner>=0?1.0:0)+rng.u();if(v>bv){bv=v;bm=w;}}if(bm<0)bm=moms[rng.i((int)moms.size())];int f=P[bm].partner;int id=newPerson(bm,f,day-a*360-rng.i(360),rng.i(2));Person&p=P[id];p.hh=P[bm].hh;p.town=P[bm].town;H[p.hh].mem.push_back(id);P[bm].parity++;P[bm].lastChild=max(P[bm].lastChild,p.born);p.edu=(float)max(0,min(a-6,(int)pol.compulsory_age-6+1));p.enrolled=a>=6&&a<pol.compulsory_age+(a<19&&rng.u()<.7?3:0);p.status=a>=6?STUDENT:CHILD;p.health=(float)clamp(.97+.03*rng.n(),.6,1);p.wageNoise+=0;p.parentEarn=(float)((P[bm].earnAvg+(f>=0?P[f].earnAvg:0))/(f>=0?2:1));p.ideoE=P[bm].ideoE*.5f;p.ideoS=P[bm].ideoS*.5f;}
 // wealth and dwellings
 for(int h=0;h<(int)H.size();h++){Person&p=P[H[h].mem[0]];double a=age(p);double w=std::exp(1.15*initIneq*rng.n()+.35*p.t[PATI]+.3*(p.edu-12)*.2)*(.25+a/55);H[h].cash=W0*4.8*w*H[h].mem.size()*.6;H[h].perm=W0*.9;H[h].shares=std::exp(2.4*initIneq*rng.n()+.02*a);}
 vector<int> rich=richList();for(int h=0;h<(int)H.size();h++){Household&x=H[h];double own=clamp(-.15+.013*age(P[x.mem[0]])+.12*std::log(x.cash/(5.6*W0)+.1),.05,.9);int o=rng.u()<own?h:(rng.u()<.18+pol.public_housing*.3?-1:rich[rng.i((int)rich.size())]);float q=(float)clamp(.75+.25*std::log1p(x.cash/(5.6*W0))+.15*rng.n(),.5,2.2);int d=addDwelling(x.town,o,q);x.dwelling=d;D[d].hh=h;if(o==h&&age(P[x.mem[0]])<60)x.mortgage=46*W0*q*.55*rng.u();}
 for(size_t t=0;t<T.size();t++){int n=0;for(auto&d:D)n+=d.town==(int)t;for(int k=0;k<(int)(n*.05)+1;k++)addDwelling((int)t,rich[rng.i((int)rich.size())],(float)(.7+.5*rng.u()));}
 // social ties
 for(int i=0;i<(int)P.size();i++)for(int k=0;k<4;k++)befriend(i,pickFriend(i));
 for(auto&p:P)if(p.alive)popNow++;for(auto&t:T)t.pop=0;for(auto&p:P)T[p.town].pop++;
}
int pickFriend(int i){const Person&p=P[i];int best=-1;double bv=-1e9;for(int k=0;k<14;k++){int c;if(k<4&&p.friends[0]>=0){int f=p.friends[rng.i(8)];c=f>=0?P[f].friends[rng.i(8)]:rng.i((int)P.size());if(c<0)c=rng.i((int)P.size());}else c=rng.i((int)P.size());const Person&q=P[c];if(c==i||!q.alive)continue;double v=-(p.town!=q.town?4:0)-std::fabs(p.born-q.born)/2900.0-(p.culture!=q.culture?1.3:0)-std::fabs(p.edu-q.edu)*.12-1.1*std::fabs(p.ideoS-q.ideoS)-.8*std::fabs(p.ideoE-q.ideoE)+(p.employer>=0&&p.employer==q.employer?1.8:0)+.4*q.t[EXTR]+rng.u();if(v>bv){bv=v;best=c;}}return best;}
void befriend(int a,int b){if(b<0||a==b)return;for(int k=0;k<8;k++)if(P[a].friends[k]==b)return;for(int s=0;s<2;s++){int slot=-1;for(int k=0;k<8;k++)if(P[a].friends[k]<0){slot=k;break;}if(slot<0)slot=rng.i(8);P[a].friends[slot]=b;std::swap(a,b);}}

// ---- demography
double mortality(const Person&p)const{double a=age(p);double b=par.gompertz_slope;double base=(p.sex?1.55e-5:2.45e-5)*std::exp(b*a)*1.55+(a>15&&!p.sex?2.8e-4:1e-4);if(a<1)base+=.0032*(1.8-careAccess*.8)*(devLevel<.5?6:1);else if(a<5&&devLevel<.5)base+=.003*(2-careAccess);
 double z=p.incomeZ;double k=p.sex?par.income_mortality_f:par.income_mortality_m;double m=base*par.mortality_scale*std::exp(-k*clamp(z,-2.6,2.6)*(1.25-.35*(1-pol.health_copay)));m*=1+1.3*sq(1-p.health)+(p.chronic?.45*(1.6-careAccess):0);m*=1+.65*(1-careAccess);m*=1+.10*T[p.town].poll;m*=1+.25*(p.stress-.35);if(H[p.hh].hungry)m*=1.35;m*=std::exp(-.35*(tfp-1));return m*(devLevel<.5?1.35:1);}
void demographyMonth(){
 for(auto&r:dthA)for(double&x:r)x*=std::exp(-1/120.0);for(auto&r:expA)for(double&x:r)x*=std::exp(-1/120.0);for(double&x:brthA)x*=std::exp(-1/36.0);for(double&x:womA)x*=std::exp(-1/36.0);
 int n=(int)P.size();vector<vector<int>> singles(T.size());double conf=confidence;
 P.reserve(P.size()+popNow/20+200);for(int i=0;i<n;i++){Person&p=P[i];if(!p.alive)continue;double a=age(p);expA[p.sex][min(21,(int)(a/5))]+=1/12.0;
  if(U(i,40)<1-std::exp(-mortality(p)/12)){kill(i);continue;}
  if(p.prisonM>0)continue;
  if(p.sex&&a>=15&&a<50){int k=(int)((a-15)/5);womA[k]+=1/12.0;
   if(p.partner>=0||a>24){static const double fs[7]={.012,.058,.118,.122,.062,.013,.001};double f=fs[k]*2.05*par.fertility_scale*(p.partner>=0?1.32:.22);static const double pm[6]={1.25,1.42,.52,.30,.22,.12};f*=pm[min(5,p.parity)];f*=std::exp(-.030*(p.edu-12))*(1+.45*(pol.child_benefit-.05)*4+.12*(pol.childcare-.5));f*=.88+.24*conf;f*=1+.10*clamp(p.incomeZ,-1,2)*(p.edu>13?1:0);if(H[p.hh].dwelling<0)f*=.5;f*=1-.12*clamp(T[p.town].hpi-1,-1,2);if(day-p.lastChild<540)f*=.05;if(devLevel<.5)f*=clamp(1.5-.35*(tfp-1),.6,1.5);if(p.consc<-5)f=0;
    if(U(i,41)<f/12){giveBirth(i);}}}
  if(p.partner<0&&a>=19&&a<75&&p.hh>=0)singles[p.town].push_back(i);
  if(p.partner>i&&U(i,42)<par.divorce_rate/12*std::exp(.35*(p.t[NEUR]+P[p.partner].t[NEUR])*.5+1.2*(p.stress-.35)-.012*(a-40)))divorce(i);
  // leaving home
  if(a>=19&&a<34&&p.partner<0&&H[p.hh].mem.size()>1){bool withPar=false;for(int m:H[p.hh].mem)if(m==p.mother||m==p.father)withPar=true;if(withPar&&(p.status==EMPLOYED||p.enrolled)&&U(i,43)<(p.status==EMPLOYED?.030:.012)){int dw=findDwelling(p.town,p.wage*.8+avgWage*.1);if(dw>=0&&rentOf(D[dw])<max(.45*p.wage,.25*avgWage)){int h=splitOff(i);H[h].perm=max((double)p.wage*.75,.3*avgWage);settle(h,dw);log(i,E_LEFTHOME);}}}
 }
 for(auto&v:singles){for(size_t i=v.size();i>1;i--)std::swap(v[i-1],v[rng.i((int)i)]);for(int i:v){Person&p=P[i];if(!p.alive||p.partner>=0||p.sex)continue;double a=age(p);if(U(i,44)>(a<40?.036:.014)*(.8+.15*p.t[EXTR]))continue;int best=-1;double bv=-3.2;for(int k=0;k<30;k++){int c=v[rng.i((int)v.size())];Person&q=P[c];if(!q.sex||q.partner>=0||!q.alive||c==i||q.mother==p.mother&&p.mother>=0||q.father==i||p.mother==c)continue;double da=age(p)-age(q)-2;double u=-std::fabs(da)/4.0-par.assortative_mating*(std::fabs(p.edu-q.edu)*.5+std::fabs(p.t[OPEN]-q.t[OPEN])*.3)-(p.culture!=q.culture?1.6:0)-.6*std::fabs(p.ideoS-q.ideoS)+.5*q.incomeZ*.3+rng.n()*.5;if(u>bv){bv=u;best=c;}}if(best>=0)marry(i,best);}}
 migration();
}
int giveBirth(int i){int f=P[i].partner;int id=newPerson(i,f,day,rng.i(1000)<488);Person&c=P[id];Person&p=P[i];c.hh=p.hh;c.town=p.town;H[p.hh].mem.push_back(id);p.parity++;p.lastChild=day;c.parentEarn=(float)((p.earnAvg+(f>=0?P[f].earnAvg:0))/(f>=0?2:1));c.ideoE=p.ideoE*.5f;c.ideoS=p.ideoS*.5f;log(id,E_BORN);log(i,E_CHILD,id);if(f>=0)log(f,E_CHILD,id);fl.births++;int k=(int)((age(p)-15)/5);if(k>=0&&k<7)brthA[k]+=1;return id;}
void marry(int i,int q){Person&a=P[i],&b=P[q];a.partner=q;b.partner=i;auto alone=[&](int x){for(int m:H[P[x].hh].mem)if(m==P[x].mother||m==P[x].father)return false;return true;};int keep,mover;if(alone(i)&&(H[a.hh].dwelling>=0||!alone(q))){keep=i;mover=q;}else if(alone(q)){keep=q;mover=i;}else{int h=splitOff(i);int dw=findDwelling(a.town,a.wage+b.wage+avgWage*.2);if(dw>=0)settle(h,dw);keep=i;mover=q;}
 int from=P[mover].hh,to=P[keep].hh;if(from!=to){bool al=true;for(int m:H[from].mem)if(m==P[mover].mother||m==P[mover].father)al=false;vector<int> mv;mv.push_back(mover);for(int m:H[from].mem)if(m!=mover&&(P[m].mother==mover||P[m].father==mover)&&(al||age(P[m])<18))mv.push_back(m);double share=al?1:.1;if(al&&mv.size()==H[from].mem.size()){ // whole household merges
    Household&x=H[from],&y=H[to];y.cash+=x.cash;y.mortgage+=x.mortgage;y.loan+=x.loan;y.shares+=x.shares;y.perm+=x.perm*.8;x.cash=x.mortgage=x.loan=x.shares=0;for(auto&d:D)if(d.owner==from)d.owner=to;for(auto&f:F)if(f.owner==from)f.owner=to;for(auto&p:proj)if(p.owner==from)p.owner=to;}
   else{double c=max(0.0,H[from].cash)*share;H[from].cash-=c;H[to].cash+=c;}
   for(int m:mv)joinHH(m,to);}
 a.stress*=.85f;b.stress*=.85f;log(i,E_MARRY,q);log(q,E_MARRY,i);}
void divorce(int i){int q=P[i].partner;if(q<0)return;P[i].partner=P[q].partner=-1;log(i,E_DIVORCE,q);log(q,E_DIVORCE,i);if(P[i].hh!=P[q].hh)return;int m=P[i].sex?q:i;int h=splitOff(m);int dw=findDwelling(P[m].town,P[m].wage+avgWage*.2);if(dw>=0)settle(h,dw);P[i].stress=min(1.f,P[i].stress+.25f);P[q].stress=min(1.f,P[q].stress+.25f);}
double netMigA=0;
void migration(){double pull=clamp(1+1.5*(par.natural_unemployment+.02-unemp)*8+.4*(GDPmReal/max(1,popNow)/(W0*.9*tfp)-1),.1,2.2);double want=pol.immigration*popNow/12/1.9*pull;int k=(int)std::floor(want+rng.u());for(int z=0;z<k;z++)immigrate(rng.i((int)T.size()));
 for(int hi=0;hi<(int)H.size();hi++){Household&h=H[hi];if(!h.alive||h.mem.empty())continue;Person&p=P[h.mem[0]];double a=age(p);if(a<18||a>60)continue;double r=.0011*(p.happy<4.5?3:1)*(p.status==UNEMPLOYED?2.2:1)*(regime<.4?1.5:1);if(U(hi,46)<r/12*1.6)emigrate(hi);}}
int immigrate(int town){int t=town;int h=newHousehold(t);double a=20+22*rng.u()*rng.u()+6*rng.u();int s=rng.i(2);int id=newPerson(-1,-1,day-(int)(a*360),s);auto init=[&](int x,double ag){Person&p=P[x];p.culture=rng.u()<.65;p.immigrant=true;p.edu=(float)clamp(std::round(11.5+2.4*rng.n()+p.t[COG]),4,20);p.exper=(float)max(0.0,ag-p.edu-6)*.6f;p.careerWage=.5;p.status=UNEMPLOYED;p.hh=h;p.town=t;H[h].mem.push_back(x);p.ideoE=(float)clamp(-.1+.3*rng.n(),-1,1);p.ideoS=(float)clamp(.1+.3*rng.n(),-1,1);log(x,E_IMMIG);};init(id,a);fl.mig++;
 if(rng.u()<.5){int q=newPerson(-1,-1,day-(int)((a+rng.n()*2)*360),1-s);init(q,a);P[q].culture=P[id].culture;P[id].partner=q;P[q].partner=id;fl.mig++;if(a>25&&rng.u()<.5){int m=P[id].sex?id:q;int c=newPerson(m,P[m].partner,day-(int)(min(a-20,12.0)*rng.u()*360),rng.i(2));Person&p=P[c];p.hh=h;p.town=t;H[h].mem.push_back(c);p.immigrant=true;p.edu=(float)max(0.0,std::floor(age(p)-6));p.enrolled=age(p)>=6;p.status=p.enrolled?STUDENT:CHILD;P[m].parity++;P[m].lastChild=p.born;fl.mig++;}}
 double c=W0*cpi*(.5+2*rng.u());H[h].cash=c;NFA+=c;H[h].perm=avgWage*.4;int dw=findDwelling(t,avgWage*.8);if(dw>=0)settle(h,dw);for(int k=0;k<2;k++)befriend(id,pickFriend(id));return h;}
void emigrate(int hi){Household&h=H[hi];auto m=h.mem;for(auto&d:D)if(d.owner==hi)return;for(auto&f:F)if(f.alive&&f.owner==hi)return;double c=h.cash;if(c<0||h.mortgage>0)return;double r=min(h.loan,c);h.loan-=r;h.cash-=r;c-=r;NFA-=c;h.cash=0;for(int x:m){leaveJob(x);Person&p=P[x];p.alive=false;p.died=day;p.life.push_back({day,E_MOVED,-99});fl.mig--;if(p.partner>=0){P[p.partner].partner=-1;p.partner=-1;}}h.mem.clear();dissolve(hi,-1);}

// ---- school year, once a year
void schoolYear(){
 double pup=0,staff=0;for(auto&p:P)if(p.alive&&p.enrolled)pup++;for(auto&f:F)if(f.alive&&f.sector==EDU)staff+=f.Leff;double ref=1/ (devLevel<.5?18.0:12.5);schoolQ=clamp((staff/max(1.0,pup))/ref/max(.3,effAvg*1.15),.3,1.8);
 for(int i=0;i<(int)P.size();i++){Person&p=P[i];if(!p.alive)continue;double a=age(p);if(a<5.5||a>32)continue;
  if(a<8&&!p.enrolled&&p.edu<1){p.enrolled=true;p.status=STUDENT;log(i,E_SCHOOL);continue;}if(!p.enrolled)continue;p.edu+=(float)1;
  p.wageNoise+=(float)(.010*(schoolQ-1)+.0022*clamp(p.parentEarn-1,-1,2)); // school quality and home environment add to skill
  {double pe=0;int c=0;for(int q:{p.mother,p.father})if(q>=0){pe+=P[q].earnAvg;c++;}if(c)p.parentEarn+=(float)(.15*(pe/c-p.parentEarn));}
  if(a<pol.compulsory_age)continue;double pe=0;int np=0;for(int q:{p.mother,p.father})if(q>=0){pe+=P[q].edu;np++;}pe=np?pe/np:12;const Household&h=H[p.hh];double afford=pol.tuition*avgWage/max(avgWage*.5,h.perm*3);
  double c=p.edu<12?(devLevel<.5?-.4:2.3):p.edu==12?.05:p.edu==15?-.35:p.edu<15?2.6:p.edu<17?2.0:p.edu<18?-1.6:-2.2;c+=.85*p.t[COG]+.35*p.t[CONS]+.16*(pe-12.5)+.35*clamp(p.parentEarn-1,-1,1.5)+.5*(schoolQ-1)-(p.edu>=12?2.6*afford:.4*pol.tuition)-(H[p.hh].hungry?.5:0);
  bool cont=Uc(i,(int)(50+p.edu))<logis(c)&&p.edu<20;if(p.consc<-4)cont=true;if(cont){if(p.edu>=12){double fee=min(pol.tuition*avgWage,max(0.0,H[p.hh].cash*.5));H[p.hh].cash-=fee;tax(govSink,fee);fl.taxOther+=fee;}continue;}
  p.enrolled=false;p.status=UNEMPLOYED;p.unempM=0;p.exper=0;p.careerWage=.6;
  // family advantage beyond schooling: contacts, neighbourhood, early environment; stronger where childcare and support are thin
  p.wageNoise+=(float)((.10+.16*(1-pol.childcare)+.22*min(1.0,pol.tuition)+.10*clamp(1.2-schoolQ,0,1))*std::log(clamp(p.parentEarn,.2,4)));log(i,E_GRAD,(int)p.edu);}
}

// ---- health
void healthMonth(){
 double staff=0,need=0;for(auto&f:F)if(f.alive&&f.sector==HEALTH)staff+=f.Leff;for(auto&p:P)if(p.alive)need+=.35+(p.chronic?1.6:0)+(age(p)>70?1.1:0)+(p.inf==2?.8*(path.ifr>.002?4:1):0);double ref=(devLevel<.5?.036:.050);careCap=staff/max(1.0,need*ref*max(.3,effAvg)*1.0);careAccess=clamp(1-std::exp(-2.6*careCap)*1.0,.1,1);
 for(int i=0;i<(int)P.size();i++){Person&p=P[i];if(!p.alive)continue;double a=age(p);const Household&h=H[p.hh];double aff=clamp(1-pol.health_copay*clamp(1.3-h.perm/h.eq/max(1.0,avgWage),0,1.3)*1.1,0,1);double care=careAccess*aff;double pol_=T[p.town].poll;
  double on=.00018*std::exp(.052*(a-20))*(1+.35*clamp(-p.incomeZ,-1.5,2.5)*.7+.25*pol_+.5*(p.stress-.35)-.12*p.t[CONS]);if(!p.chronic&&U(i,60)<on){p.chronic=true;log(i,E_ILL);}else if(p.chronic&&U(i,60)<.0035*care*(a<60?1.6:.6)){p.chronic=false;log(i,E_RECOVER);}
  double tgt=clamp(1.0-.0038*max(0.0,a-20)-(p.chronic?.24*(1.35-.65*care):0)-.16*(p.stress-.3)-(h.hungry?.15:0)-.03*pol_-(h.dwelling<0?.1:0)+.02*p.t[CONS],.05,1);p.health+=(float)(.12*(tgt-p.health)+.012*Nn(i,61));p.health=(float)clamp(p.health,.03,1);
  if(!p.disabled&&p.health<.33&&a<pol.retirement_age&&a>18&&U(i,62)<.04)p.disabled=true;else if(p.disabled&&p.health>.6&&U(i,62)<.05)p.disabled=false;}
 if(path.pandemic){double t=(day-path.start)/30.0;if(t>9)path.vax=min(.9,path.vax+.075*pol.vaccination*1.4);if(t>48&&infected.size()<3){path=Pathogen();say(4,"The pandemic is over");}}
 else if((day/30)%12==10&&infected.empty())for(int k=0;k<max(3,popNow/700);k++)infect(rng.i((int)P.size()));
}
bool infect(int i){Person&p=P[i];if(!p.alive||p.inf||p.immuneUntil>day)return false;if(path.pandemic){if(rng.u()<path.vax*.7)return false;}else if(rng.u()<pol.vaccination*.45)return false;p.inf=1;p.infDay=day+2+rng.i(3);infected.push_back(i);return true;}
double ifrOf(const Person&p)const{return min(.35,path.ifr*std::exp(.095*(age(p)-58)))*(1.5-.5*p.health)*(1.7-.7*careAccess/(1+2.0*max(0.0,(double)infected.size()/max(1,popNow)-.02)*8))*(1-path.vax*.75);}
void epidemicDay(){if(infected.empty())return;double L=pol.lockdown;static const double wH=.30,wF=.13,wC=.15;double wW=par.work_contact;double beta=path.r0/6.0;vector<int> cur=infected;
 for(int i:cur){Person&p=P[i];if(!p.alive){p.inf=0;continue;}if(p.inf==1){if(day>=p.infDay){p.inf=2;p.infDay=day+6;if(path.pandemic&&p.life.size()<400)log(i,E_INFECT);}continue;}if(p.inf!=2)continue;
  if(day>=p.infDay){if(U(i,70)<ifrOf(p)){kill(i,true);continue;}p.inf=3;p.immuneUntil=day+(path.pandemic?300:330)+rng.i(260);continue;}
  auto tryc=[&](double w,auto pick){double e=beta*w*(1+.15*p.t[EXTR]);int n=(int)std::floor(e+rng.u());while(n-->0){int c=pick();if(c>=0&&P[c].alive&&P[c].inf==0)infect(c);}};
  const Household&h=H[p.hh];tryc(wH*min(1.5,(h.mem.size()-1)/1.6),[&]{return h.mem[rng.i((int)h.mem.size())];});
  if(p.employer>=0&&F[p.employer].w.size()>1)tryc(wW*1.35*(1-.7*L),[&]{auto&w=F[p.employer].w;return w[rng.i((int)w.size())];});else if(p.enrolled)tryc(wW*1.35*(1-.85*L),[&]{for(int k=0;k<8;k++){int c=rng.i((int)P.size());if(P[c].alive&&P[c].enrolled&&P[c].town==p.town)return c;}return -1;});
  tryc(wF*(1-.5*L),[&]{return p.friends[rng.i(8)];});tryc(wC*2.0*(1-.75*L),[&]{for(int k=0;k<6;k++){int c=rng.i((int)P.size());if(P[c].alive&&(P[c].town==p.town||k==5))return c;}return -1;});}
 size_t w=0;for(size_t k=0;k<infected.size();k++){Person&p=P[infected[k]];if(p.alive&&(p.inf==1||p.inf==2))infected[w++]=infected[k];else if(p.inf==3)p.inf=0;}infected.resize(w);
}
