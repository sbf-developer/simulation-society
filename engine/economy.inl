// Firms, labour market, households' budgets, goods markets, bank, treasury, housing. Included inside struct Sim.
double Abase[NP]={0},worldX=0,effAvg=1;double Dn[NP]={0},phi[NP]={0};double unmet=0;double bankProfit=0;vector<double> firmPay;double sharesTot=1;
double y0(int s)const{double va=1;for(int j=0;j<NP;j++)va-=IO[s][j];return va;}
double greenCost()const{return max(.55,1.32*std::exp(-.018*day/360.0))*(1-.55*pol.renewable_subsidy);}
double fossilCost()const{return (1+.9*sq(1-fossil/max(1e-9,fossil0ref)))*energyShock+pol.carbon_tax;}
double fossil0ref=1,ore0ref=1;
double eff(const Person&p)const{return std::exp(p.skill);}
double fitTo(const Person&p,int s)const{return std::exp(-.05*max(0.0,EDREQ[s]-p.edu));}
double workEff(const Person&p,int s)const{return eff(p)*fitTo(p,s)*p.hours*(.58+.49*p.health)*((p.inf==2)?.3:1);}

int newFirm(int s,int town,int owner,double K,double A,bool pub){Firm f;f.sector=s;f.town=town;f.owner=owner;f.K=K;f.A=A;f.pub=pub;f.founded=day;f.markup=par.markup;f.wageLvl=wageIdx;f.eInt=1;f.green=greenShare;
 if(s==FOOD||s==ENERGY||s==MATERIALS)f.bld=siteBuilding(town,s);else{for(size_t i=0;i<B.size();i++)if(B[i].vacant&&B[i].type==B_FIRM0+s&&B[i].town==town){f.bld=(int)i;B[i].vacant=false;break;}
  if(f.bld<0){double r=T[town].r;double pr=s==GOODS||s==CONSTRUCTION?r*.92:s==KNOWLEDGE?r*.22:s==SERVICES?r*(.12+.5*rng.u()):r*.3;f.bld=addBuilding(town,B_FIRM0+s,pr,1);}}
 F.push_back(f);int id=(int)F.size()-1;B[f.bld].firm=id;return id;}

void hire(int pid,int fid){Person&p=P[pid];Firm&f=F[fid];if(p.employer>=0)leaveJob(pid);p.employer=fid;f.w.push_back(pid);p.status=EMPLOYED;p.unempM=0;
 double wc=1;double u=T[f.town].unemp;wc=std::pow(clamp(u,.01,.4)/max(.01,unemp),par.wage_curve);
 p.wage=(float)(f.wageLvl*wc*eff(p)*fitTo(p,f.sector)*(p.sex?1-par.gender_wage_gap*(1-.5*pol.anti_discrimination):1));p.hours=1;}
void leaveJob(int pid){Person&p=P[pid];if(p.employer<0)return;auto&w=F[p.employer].w;for(size_t i=0;i<w.size();i++)if(w[i]==pid){w[i]=w.back();w.pop_back();break;}p.lastWage=p.wage;p.employer=-1;p.wage=0;}
void fire(int pid){leaveJob(pid);Person&p=P[pid];p.status=UNEMPLOYED;p.unempM=0;p.benefitLeft=(int)pol.benefit_months;log(pid,E_FIRED);}

double participationProb(const Person&p)const{double a=age(p);double base=p.sex?.90:.95;if(a<25)base-=.07;if(a>55)base-=.018*(a-55);if(p.sex&&day-p.lastChild<360*5)base-=.22*(1-.75*pol.childcare);
 const Household&h=H[p.hh];base-=par.income_effect_labor*(h.unearned/max(1.0,avgWage))+.25*max(0.0,pol.social_floor-.2)*(p.lastWage<avgWage*.6);if(p.trial)base-=par.income_effect_labor*trialAmt;if(p.disabled)base-=.5;if(p.health<.5)base-=(.5-p.health);return base;}

void initEconomy(){
 W0=3000*devLevel;for(double&x:P_s)x=1;Pw=1;fx=1;wageIdx=W0;avgWage=medWage=W0;
 double cu=1.0+pol.social_contributions,dep=par.depreciation*48,in=.3*48*.05/12;double k48=48*W0;
 for(int s=0;s<NP;s++){double y=(cu+dep+in)*(1+par.markup)/y0(s)*W0;Abase[s]=y/std::pow(k48,par.capital_share);}
 Abase[ENERGY]*=std::pow(max(1.0,resourceRich),.35);Abase[MATERIALS]*=std::pow(max(1.0,resourceRich),.12);
 // labour force
 vector<vector<int>> lf(T.size());int tot=0;for(int i=0;i<(int)P.size();i++){Person&p=P[i];double a=age(p);if(a>=18&&a<pol.retirement_age&&!p.enrolled&&Uc(i,1)<participationProb(p)){lf[p.town].push_back(i);tot++;}}
 double ne=tot*.94;double vapw=(cu+dep+in)*(1+par.markup);double pubShare=(pol.health_spending+pol.education_spending+pol.police_spending+pol.administration)*.72;
 double npriv=ne/(1+pubShare/(1-pubShare)*vapw/cu);double gdp=npriv*vapw*W0/(1-pubShare);GDPm=GDPmReal=gdp;
 // Leontief demand by sector
 double fd[NP]={.085,.035,.0,.20,.12,.29,.12};double xs[NP]={.12,.10,.10,.50,0,0,.18};xs[ENERGY]*=resourceRich;xs[MATERIALS]*=std::sqrt(resourceRich);double xt=0;for(double v:xs)xt+=v;for(int s=0;s<NP;s++)expShare[s]=xs[s]/xt;
 worldX=.24*gdp*(resourceRich>1?1.6:1);for(int s=0;s<NP;s++)fd[s]=fd[s]*gdp+worldX*expShare[s]*.9;
 double x[NP];for(int s=0;s<NP;s++)x[s]=fd[s];for(int it=0;it<40;it++)for(int s=0;s<NP;s++){double v=fd[s];for(int j=0;j<NP;j++)v+=IO[j][s]*x[j];double imp=s==CONSTRUCTION||s==SERVICES?0:.2;x[s]=v*(1-imp);}
 double hs=0,hd[NP];for(int s=0;s<NP;s++){hd[s]=x[s]*y0(s)/(vapw*W0);hs+=hd[s];}for(int s=0;s<NP;s++)hd[s]*=npriv/hs;
 vector<int> rich=richList();
 for(size_t t=0;t<T.size();t++){auto&l=lf[t];for(size_t i=l.size();i>1;i--)std::swap(l[i-1],l[rng.i((int)i)]);size_t at=0;double sh=l.size()/max(1.0,(double)tot);
  auto fill=[&](int fid,int n){double Lf=0;for(int k=0;k<n&&at<l.size();k++){int pid=l[at++];hire(pid,fid);Lf+=workEff(P[pid],F[fid].sector);}return Lf;};
  double pubN[4]={pol.health_spending,pol.education_spending,pol.police_spending,pol.administration};for(int k=0;k<4;k++){int s=HEALTH+k;int b=addBuilding((int)t,B_FIRM0+s,k==3?55:T[t].r*(.25+.15*k),1);Firm f;f.pub=true;f.sector=s;f.town=(int)t;f.bld=b;f.wageLvl=W0;F.push_back(f);int id=(int)F.size()-1;B[b].firm=id;fill(id,(int)std::round(pubN[k]*.72*gdp/(cu*W0)*sh));}
  for(int s=0;s<NP;s++){double need=hd[s]*sh;while(need>.5){int n=(int)clamp(std::ceil(1.6/std::pow(max(rng.u(),.004),.95)),1,max(1.0,need));need-=n;int o=rich[(int)(rich.size()*std::pow(rng.u(),1.7))%rich.size()];int id=newFirm(s,(int)t,o,k48*n,std::exp(.12*rng.n()),false);double Lf=max(.3,fill(id,n));Firm&f=F[id];f.K=k48*Lf;f.founded=day-rng.i(3600);double y=Abase[s]*Lf*std::pow(k48,par.capital_share);f.expD=f.dem=y;f.q=f.qcap=y;f.inv=s==SERVICES||s==CONSTRUCTION?0:y;f.cash=2.2*W0*Lf;f.loan=.2*f.K;for(int j=0;j<NP;j++)f.inp[j]=IO[s][j]*y*1.3;}}
  for(;at<l.size();at++){P[l[at]].status=UNEMPLOYED;P[l[at]].benefitLeft=6;P[l[at]].lastWage=(float)W0;}}
 Building pr;{int b=addBuilding(0,B_PRISON,T[0].r+40,1);(void)b;}{Town&t=T[0];float bx=t.x,bz=t.z;bool ok=false;for(double r=t.r;r<t.r+1500&&!ok;r+=30)for(int a=0;a<24&&!ok;a++){float X=(float)(t.x+std::cos(a*.2618)*r),Z=(float)(t.z+std::sin(a*.2618)*r);if(std::fabs(X)<HALF*.95&&std::fabs(Z)<HALF*.95&&heightAt(X,Z)<0&&heightAt(X,Z)>-12){bx=X;bz=Z;ok=true;}}if(ok){Building q;q.type=B_PORT;q.town=0;q.x=bx;q.z=bz;B.push_back(q);}}
 fossil=resourceRich*GDPm*12*.09*220;ore0ref=oreRes=GDPm*12*.12*400*std::sqrt(resourceRich);fossil0ref=fossil;fossil0=fossil;ore0=oreRes;KG=KGref=GDPm*12*.5;
 // money stocks: choose public debt so that the bank starts with 10% equity on assets
 double dep_=0,ln=0;for(auto&h:H){dep_+=h.cash;ln+=h.mortgage;}for(auto&f:F){dep_+=f.cash;ln+=f.loan;}bankE=.1*ln;govB=dep_+bankE-ln;NFA=0;double cap=.75*gdp*12;if(govB>cap||govB<.2*gdp*12){NFA=govB-clamp(govB,.2*gdp*12,cap);govB-=NFA;}
 nextElection=720;initGovernment();
}
double expShare[NP]={0};

void economyMonth(){for(auto&h:H){h.income=h.market=0;for(double&b:h.bud)b=0;}centralBank();planFirms();labourMarket();produce();households();goodsMarket();settleFirms();housingMonth();bankAndTreasury();}

double inflS=.02;
void centralBank(){
 double tgt=pol.policy_rate>=0?pol.policy_rate:clamp(.02+inflS+.6*(inflS-pol.inflation_target)+.6*(par.natural_unemployment-unemp),0,.35);inflS+=.18*(infl-inflS);
 rate+= (tgt-rate)*(pol.policy_rate>=0?.5:.08);piE+=.08*((.6*pol.inflation_target+.4*infl)-piE);
 Pw*=std::pow(1.02,1/12.0);tfp*=1+(par.tfp_growth+par.rnd_return*(pol.rnd_spending-.007)+aiShock*.03)/12;aiShock*=.985;tradeShock+=(1-tradeShock)*.05;energyShock+=(1-energyShock)*.06;worldX*=std::pow(1.02,1/12.0)*(1+par.tfp_growth/12);
}
double loanRate()const{return rate+.02+max(0.0,pol.capital_requirement-.08)*.15;}
double infraF()const{return std::pow(clamp(KG/max(1.0,KGref),.2,4),.08);}

void planFirms(){
 for(int i=0;i<(int)F.size();i++){Firm&f=F[i];if(!f.alive)continue;double L=0;for(int w:f.w)L+=workEff(P[w],f.sector);f.Leff=L;
  if(f.pub){double b[4]={pol.health_spending,pol.education_spending,pol.police_spending,pol.administration};double sh=T[f.town].pop/max(1.0,(double)popNow);double bud=b[f.sector-HEALTH]*.72*GDPm*sh*spendAdj;if(f.vac>0)f.prem=min(.35,f.prem+.012);else f.prem=max(0.0,f.prem-.004);f.wageLvl+=(wageIdx*(1+f.prem)-f.wageLvl)*.1;double wb=0;for(int w:f.w)wb+=P[w].wage;double per=f.w.empty()?wageIdx:wb/f.w.size();double want=bud/((1+pol.social_contributions)*max(per,1.0));int d=(int)std::floor(want-f.w.size()+rng.u());f.vac=max(0,min(d,1+(int)(f.w.size()*.08)));if(d<-1-(int)(.04*f.w.size())&&!f.w.empty()){int n=min((int)f.w.size(),1+(int)(-d*.1));while(n--)fire(f.w[rng.i((int)f.w.size())]);}continue;}
  int s=f.sector;bool store=s!=SERVICES&&s!=CONSTRUCTION;
  f.expD+=.22*(f.dem-f.expD);if(f.expL<=0)f.expL=f.expD;f.expL+=.045*(f.expD-f.expL);double q=store?f.expD+.2*(f.expD*1.0-f.inv):f.expD*1.03;if(pol.lockdown>0&&(s==SERVICES||s==CONSTRUCTION||s==GOODS))q*=1-pol.lockdown*(s==SERVICES?.45:.2);f.qplan=max(q,0.0);
  double rw=(f.wageLvl/cpi)/(W0*tfpRef());double Ak=Abase[s]*f.A*tfp*infraF()*std::pow(max(f.K,1.0),par.capital_share);
  f.Lwant=std::pow(f.qplan/max(Ak,1e-9),1/(1-par.capital_share))*std::pow(clamp(rw,.3,3),-par.labor_demand_elasticity*.5);
  double eA=f.w.empty()?1:max(.3,L/f.w.size());double gap=(f.Lwant-L)/eA;f.vac=0;
  if(gap>0)f.vac=(int)min(std::floor(gap+rng.u()),1+f.w.size()*.14);
  else if(f.w.size()>0&&-gap>.06*f.w.size()+.3){double n=(L-L*std::pow(clamp(f.Lwant/max(L,1e-9),.01,1),.45))/eA*(.21*(1-.65*pol.labor_protection));int k=(int)std::floor(n+rng.u());while(k-->0&&f.w.size()>0){ // least productive leave first
    int wi=0;double wv=1e9;for(int t=0;t<3;t++){int c=rng.i((int)f.w.size());double v=workEff(P[f.w[c]],s)/max(1.f,P[f.w[c]].wage)+.0001*rng.u();if(v<wv){wv=v;wi=c;}}fire(f.w[wi]);}}
  // wages: expected inflation, productivity, labour market slack, unfilled vacancies, unions, minimum wage
  double g=(piE+par.tfp_growth)/12+par.phillips_slope*(par.natural_unemployment-unemp)*(1+pol.union_power*.5)/12+(f.vac>1?.0008:0)+.04*(wageIdx/f.wageLvl-1)+pol.union_power*.0006*(f.profAvg>0?1:-1);if(g<0)g*=1-par.downward_rigidity;f.wageLvl*=1+clamp(g,-.03,.06);
 }
}
int popNow=1;double tfpRef()const{return tfp;}

void labourMarket(){
 for(auto&t:T){t.pop=0;t.unemployed.clear();}popNow=0;double mw=pol.min_wage*medWage;
 struct V{int f;int n;};vector<vector<V>> vs(T.size());vacTot=0;for(int i=0;i<(int)F.size();i++)if(F[i].alive&&F[i].vac>0){vs[F[i].town].push_back({i,F[i].vac});vacTot+=F[i].vac;}
 vector<int> seek;double mob=.0;(void)mob;
 for(int i=0;i<(int)P.size();i++){Person&p=P[i];if(!p.alive)continue;popNow++;T[p.town].pop++;double a=age(p);if(a<16||p.prisonM>0)continue;if(p.enrolled)continue;
  if(a>=pol.retirement_age&&p.status!=RETIRED&&(p.status!=EMPLOYED||U(i,2)<.12)){leaveJob(i);p.status=RETIRED;log(i,E_RETIRED);continue;}if(p.status==RETIRED){if(a<pol.retirement_age-1)p.status=INACTIVE;else continue;}
  p.skill=(float)skillOf(p);double pp=participationProb(p);bool want=Uc(i,1)<pp;
  if(p.status==EMPLOYED){const Firm&f=F[p.employer];p.exper+=1/12.f;double tw=f.wageLvl*eff(p)*fitTo(p,f.sector)*(p.sex?1-par.gender_wage_gap*(1-.5*pol.anti_discrimination):1);
    p.wage+=(float)((tw-p.wage)*(tw>p.wage?.08:.02));if(p.wage<mw)p.wage=(float)mw;p.hours=(float)clamp(1-par.income_effect_labor*.35*(H[p.hh].unearned/max(1.0,avgWage)+(p.trial?trialAmt:0))-(p.sex&&day-p.lastChild<360*5?.18*(1-pol.childcare):0),.4,1);p.wage=max(p.wage,1.f);
    if((Uc(i,1)>pp+.02&&U(i,3)<.07)||U(i,4)<par.separation_rate*(p.happy<5?1.4:.9)){leaveJob(i);p.status=want?UNEMPLOYED:INACTIVE;p.benefitLeft=want?(int)(pol.benefit_months*.3):0;log(i,E_QUIT);}
    else if(U(i,5)<.022*par.search_intensity)seek.push_back(i);}
  else{if(!want){p.status=INACTIVE;continue;}if(p.status!=UNEMPLOYED){p.status=UNEMPLOYED;p.unempM=0;}p.unempM++;p.exper=max(0.f,p.exper-.02f);seek.push_back(i);}}
 for(size_t i=seek.size();i>1;i--)std::swap(seek[i-1],seek[rng.i((int)i)]);
 for(int pid:seek){Person&p=P[pid];int tw=p.town;bool away=false;if(rng.u()<(p.status==UNEMPLOYED?.05:.015)*(age(p)<35?2:1)&&T.size()>1){int o=rng.i((int)T.size());if(o!=tw&&T[o].unemp<T[tw].unemp+.02){tw=o;away=true;}}
  auto&v=vs[tw];if(v.empty())continue;int best=-1;double bw=0;int tries=max(1,(int)std::round(6*par.search_intensity));for(int k=0;k<tries;k++){int c=rng.i((int)v.size());if(v[c].n<=0)continue;const Firm&f=F[v[c].f];double w=f.wageLvl*fitTo(p,f.sector)*(1+.12*(rng.u()-.5));if(w>bw){bw=w;best=c;}}
  if(best<0)continue;int fid=v[best].f;double res=p.status==EMPLOYED?p.wage/eff(p)*1.06:.72*wageIdx*std::pow(.96,p.unempM)*(p.benefitLeft>0?(.75+.5*pol.unemployment_benefit):.8);if(bw<res)continue;
  double pr=.82;if(p.convictions)pr*=.55;if(p.culture)pr*=1-par.minority_penalty*(1-.7*pol.anti_discrimination);if(p.unempM>9)pr*=.8;if(bw*eff(p)<mw)pr*=clamp(bw*eff(p)/mw,.3,1);if(F[fid].sector==KNOWLEDGE&&p.edu<13)pr*=.5;if(rng.u()>pr)continue;
  hire(pid,fid);p.wage=(float)max((double)p.wage,mw);if(--v[best].n<=0){v[best]=v.back();v.pop_back();}log(pid,E_HIRED,fid);
  if(away){movePerson(pid,F[fid].town);}}
 vector<int> un(T.size(),0),em(T.size(),0);int u=0,e=0;double wb=0;vector<float> ws;double ef=0;int nm=0;for(int i=0;i<(int)P.size();i++){Person&p=P[i];if(!p.alive)continue;if(p.status==UNEMPLOYED){u++;un[p.town]++;T[p.town].unemployed.push_back(i);}else if(p.status==EMPLOYED){e++;em[p.town]++;wb+=p.wage;ws.push_back(p.wage);ef+=eff(p);nm+=p.wage<=mw*1.005;}}
 employedTot=e;unemp=u/max(1.0,(double)(u+e));for(size_t t=0;t<T.size();t++)T[t].unemp=un[t]/max(1.0,(double)(un[t]+em[t]));if(e){avgWage+=.3*(wb/e-avgWage);effAvg=ef/e;std::nth_element(ws.begin(),ws.begin()+ws.size()/2,ws.end());medWage+=.2*(ws[ws.size()/2]-medWage);mwShare=nm/(double)e;}
 double wl=0;int n=0;for(auto&f:F)if(f.alive&&!f.pub&&!f.w.empty()){wl+=f.wageLvl*f.w.size();n+=(int)f.w.size();}if(n)wageIdx=wl/n;
}
double mwShare=0;
double skillOf(const Person&p)const{double x=p.exper;return par.return_schooling*(p.edu-12)*(devLevel<.5?1.1:1)+par.return_cognitive*p.t[COG]+par.return_conscientious*p.t[CONS]+par.experience_gain*x-par.experience_decay*x*x+p.wageNoise-.36-.5*sq(par.wage_shock_sd);}

double incomeTax(double w)const{double a=pol.tax_allowance*avgWage,b1=.8*avgWage,b2=2*avgWage;if(w<=a)return 0;double t=pol.income_tax_low*(min(w,b1)-min(a,b1));if(w>b1)t+=pol.income_tax_mid*(min(w,b2)-max(b1,a));if(w>b2)t+=pol.income_tax_top*(w-max(b2,a));return min(max(t,0.0)*taxAdj*evade(),w*.9);}
double evade()const{return 1-.22*corruption;}

void produce(){
 double abs_=1;(void)abs_;
 for(int i=0;i<(int)F.size();i++){Firm&f=F[i];if(!f.alive)continue;int s=f.sector;double wb=0,L=0;for(int w:f.w){wb+=P[w].wage*P[w].hours;L+=workEff(P[w],s);}f.Leff=L;f.wageBill=wb;double sc=wb*pol.social_contributions;
  if(f.pub){double&acc=s==HEALTH?fl.sHea:s==EDU?fl.sEdu:fl.sOth;fl.Gc+=wb+sc;govPay(acc,wb+sc);tax(govSink,sc);fl.taxInc+=sc;}
  else{f.cash-=wb+sc;tax(govSink,sc);fl.taxInc+=sc;
   double A=Abase[s]*f.A*tfp*infraF()*(1-.12*(1-pol.property_rights))*(1-.10*corruption);if(s==FOOD)A*=harvest;if(s==MATERIALS)A*=.55+.45*std::sqrt(clamp(oreRes/ore0ref,0,1))*(1-.25*max(0.0,pol.land_protection-.3));if(s==ENERGY)A*=1-(1-f.green)*.5*(1-clamp(fossil/fossil0ref,0,1));if(f.strikeM>0){A*=.4;f.strikeM--;}if(pol.lockdown>0&&s!=KNOWLEDGE&&s!=FOOD&&s!=ENERGY)A*=1-.35*pol.lockdown;
   f.qcap=A*std::pow(max(L,0.0),1-par.capital_share)*std::pow(max(f.K,1.0),par.capital_share);double q=min(f.qcap,max(f.qplan*1.02,0.0));
   double lim=1;for(int j=0;j<NP;j++)if(IO[s][j]>0){double need=IO[s][j]*(j==ENERGY?f.eInt:1)*q;if(need>0){double r=f.inp[j]/need;double cr=j==ENERGY||j==MATERIALS||j==FOOD?.75:.3;if(r<1)lim=min(lim,1-cr*(1-r));}}
   q*=lim;f.q=q;for(int j=0;j<NP;j++)if(IO[s][j]>0)f.inp[j]=max(0.0,f.inp[j]-IO[s][j]*(j==ENERGY?f.eInt:1)*q);
   if(s==SERVICES||s==CONSTRUCTION)f.inv=q;else f.inv=f.inv*(s==FOOD?.985:.995)+q;
   if(s==MATERIALS)oreRes=max(0.0,oreRes-q);}
  for(int w:f.w){Person&p=P[w];double g=p.wage*p.hours;double t=incomeTax(g);Household&h=H[p.hh];h.cash+=g;h.cash-=t;tax(govSink,t);fl.taxInc+=t;h.market+=g;h.income+=g-t;p.earnAvg+=(float)((g/max(1.0,avgWage)-p.earnAvg)*.04);p.careerWage+=(float)((g/max(1.0,avgWage)-p.careerWage)*.006);}
 }
}
double govSink=0;double hungryN=0;
static double cat(int s){return MARG[s];}

void households(){
 double floor_=pol.social_floor*avgWage,ubi=pol.ubi*avgWage;hungryN=0;double totShares=0;
 for(int hi=0;hi<(int)H.size();hi++){Household&h=H[hi];if(!h.alive)continue;int ad=0,ch=0;double tr=0;double una=0;int head=h.mem[0];double pat=0;
  for(int id:h.mem){Person&p=P[id];double a=age(p);if(p.prisonM>0)continue;if(a>=18){ad++;pat+=p.t[PATI]+p.t[CONS]*.4+p.consc-1;}else ch++;if(ad&&age(P[head])<18)head=id;
   if(p.status==UNEMPLOYED&&p.benefitLeft>0){double b=min(pol.unemployment_benefit*p.lastWage,avgWage*1.1);tr+=b;govPay(fl.sWel,b);p.benefitLeft--;}
   if(p.status==RETIRED||(p.disabled&&p.status==INACTIVE)){double rel=clamp(p.careerWage,.35,1.8);double b=pol.pension_rate*rel*avgWage*min(1.0,.5+.5*spendAdj);double t=incomeTax(b);tr+=b-t;govPay(fl.sPen,b);tax(govSink,t);fl.taxInc+=t;}
   if(a>=18&&ubi>0){tr+=ubi;una+=ubi;govPay(fl.sWel,ubi);}
   if(p.trial&&trialEnd>day){double b=trialAmt*avgWage;h.cash+=b;h.income+=b;NFA+=b;} // paid from abroad so that a small trial leaves the budget alone
  }
  if(pol.child_benefit>0&&ch){double b=ch*pol.child_benefit*avgWage;tr+=b;govPay(fl.sWel,b);}
  h.eq=(float)max(1.0,1+.5*max(0,ad-1)+.3*ch);
  double inc=h.income+tr+h.capInc;if(floor_>0&&inc<floor_*h.eq&&h.cash<floor_*h.eq*4&&ad>0){double b=(floor_*h.eq-inc)*(.92-.25*corruption);if(b>0){tr+=b;govPay(fl.sWel,b);inc+=b;}}
  // interest on deposits and loans
  double di=max(0.0,rate-.012)/12*max(0.0,h.cash);h.cash+=di;bankE-=di;double li=(h.mortgage*(loanRate()-.004)+h.loan*(loanRate()+.05))/12;h.cash-=li;bankE+=li;
  h.cash+=tr;h.income+=tr;double y=h.income+h.capInc+di-li;h.unearned=(una+h.capInc+di)/max(1,ad);
  if(h.perm<=0)h.perm=max(y,1.0);h.perm+=.13*(y-h.perm);if(h.perm<0)h.perm=0;
  // mortgage amortisation
  if(h.mortgage>0){double am=min(h.mortgage,max(h.mortgage/300,h.perm*.03));if(h.cash>am){h.cash-=am;h.mortgage-=am;h.arrears=0;}else h.arrears++;}if(h.loan>0&&h.cash>h.perm){double am=min(h.loan,h.cash*.15);h.cash-=am;h.loan-=am;}
  // rent
  double rent=0;h.rentPaid=0;if(h.dwelling>=0&&D[h.dwelling].owner!=hi){rent=rentOf(D[h.dwelling]);double sup=0;if(rent>.3*y&&y<1.2*floor_*h.eq+avgWage*.3){sup=pol.housing_support*(rent-.3*max(y,0.0));govPay(fl.sWel,sup);h.cash+=sup;}double pay=min(rent,max(0.0,h.cash));h.cash-=pay;h.rentPaid=pay-sup;fl.rent+=pay;int o=D[h.dwelling].owner;if(o>=0&&H[o].alive){H[o].cash+=pay;H[o].rentIn+=pay;}else{tax(govSink,pay);fl.taxOther+=pay;}if(pay<rent*.7)h.arrears++;else if(h.arrears)h.arrears--;}
  // consumption: permanent income, transitory response, buffer stock, precaution, interest rate
  double ag=age(P[head]);double bm=par.buffer_months*std::exp(clamp(.65*pat/max(1,ad)+h.saveBias,-2.2,2))*clamp(.5+(ag-22)/45,.4,1.5);if(ag>pol.retirement_age)bm*=.7;double gap=h.cash-bm*h.perm;
  double c=h.perm*.985+par.mpc_transitory*max(-h.perm,(y-h.perm))+(gap>0?gap*(par.mpc_wealth/12+.0035):gap*.035);c*=1-.60*clamp(rate-inflS-.015,-.05,.12);c*=1-.45*clamp(unemp-par.natural_unemployment,0,.1);c*=.98+.04*confidence;c-=h.rentPaid;
  double sub=(.052*(P_s[FOOD]*(1+.5*pol.vat))+.018*P_s[ENERGY]*(1+pol.vat))*W0*std::pow(tfp,.25)*h.eq;c=max(c,sub);double av=max(0.0,h.cash);if(c>av){if(h.loan<h.perm*1.5&&sub>av){double b=min(sub-av,h.perm*.3);h.loan+=b;h.cash+=b;av+=b;}c=min(c,av);}
  h.hungry=c<sub*.9&&ad>0;if(h.hungry)hungryN+=h.mem.size();double sf=min(c,sub);double rest=c-sf;double fshare=.052*P_s[FOOD]*(1+.5*pol.vat)*W0*std::pow(tfp,.25)*h.eq/sub;
  double eAdj=std::pow(clamp(P_s[ENERGY]/cpi,.2,8),1-par.energy_elasticity);double ms=0;double m[NP];for(int s=0;s<NP;s++){m[s]=cat(s)*(s==ENERGY?eAdj:1);if(s==SERVICES)m[s]*=1-.6*pol.lockdown;ms+=m[s];}if(pol.lockdown>0){rest*=1-.25*pol.lockdown;}
  for(int s=0;s<NP;s++){double b=rest*m[s]/max(ms,1.0*(pol.lockdown>0));if(s==FOOD)b+=sf*fshare;if(s==ENERGY)b+=sf*(1-fshare);h.bud[s]=b/(1+pol.vat*(s==FOOD?.5:1));}
  h.spend=c;totShares+=h.shares;
 }
 sharesTot=max(1.0,totShares);
}

void goodsMarket(){
 for(int s=0;s<NP;s++)Dn[s]=0;
 for(auto&h:H)if(h.alive)for(int s=0;s<NP;s++)Dn[s]+=h.bud[s];
 double Pk=.4*P_s[CONSTRUCTION]+.4*P_s[GOODS]+.2*P_s[KNOWLEDGE];
 for(auto&f:F)if(f.alive&&!f.pub){double tot=0;for(int j=0;j<NP;j++){f.bud[j]=0;if(IO[f.sector][j]>0){double need=IO[f.sector][j]*(j==ENERGY?f.eInt:1)*f.qplan*1.35-f.inp[j];if(need>0){f.bud[j]=need*P_s[j];tot+=f.bud[j];}}f.ibud[j]=0;}
   double avail=max(0.0,f.cash);if(tot>avail){double cr=max(0.0,min(tot-avail,f.K*Pk*.75-f.loan));if(bankE>0&&cr>0){f.loan+=cr;f.cash+=cr;avail+=cr;}if(tot>avail){double k=avail/tot;for(double&b:f.bud)b*=k;tot=avail;}}
   // investment: replace wear, close the gap to desired capital, react to the real rate and to utilisation
   // desired capital is what would produce expected demand at the cost-minimising capital/labour ratio
   double uc=par.depreciation+max(.0006,(loanRate()-(.5*piE+.5*clamp(infl,-.02,.08)))/12),ucR=par.depreciation+.0042;double k_=48*W0*clamp((f.wageLvl/cpi)/W0,.3,30)*std::pow(ucR/uc,.4*par.invest_rate_sensitivity)*(.965+.07*confidence)*(1-.25*(pol.corporate_tax-.22))*(1-.10*(.85-pol.property_rights));
   double Ap=Abase[f.sector]*f.A*tfp*infraF();double Kd=(.25*f.expD+.75*f.expL)*(1+18*par.tfp_growth/12)*std::pow(k_,1-par.capital_share)/max(1e-9,Ap)*1.10;
   f.Kwant=Kd;double iv=par.depreciation*f.K+.035*(Kd-f.K);iv=clamp(iv,0,f.K*.05+W0*2/max(.1,cpi));double cost=iv*Pk;double own=max(0.0,f.cash-tot-1.2*f.wageBill);double cr=max(0.0,min(cost-own,(f.K*Pk*.65-f.loan)))*(bankE>0?1:0);if(f.profAvg<-.1*f.wageBill)cr*=.3;if(cost>own){f.loan+=cr;f.cash+=cr;cost=min(cost,own+cr);}
   if(f.sector==ENERGY&&pol.renewable_subsidy>0){double sb=cost*pol.renewable_subsidy*.3*f.green;govPay(fl.sOth,sb);f.cash+=sb;}
   f.ibud[CONSTRUCTION]=.4*cost;f.ibud[GOODS]=.4*cost;f.ibud[KNOWLEDGE]=.2*cost;for(int j=0;j<NP;j++)Dn[j]+=f.bud[j]+f.ibud[j];}
 // government purchases
 double gb[NP]={0};auto gp=[&](double x,int s,double sh){gb[s]+=x*sh;};double g=GDPm*spendAdj;gp(pol.health_spending*.28*g,GOODS,.55);gp(pol.health_spending*.28*g,KNOWLEDGE,.25);gp(pol.health_spending*.28*g,SERVICES,.2);gp(pol.education_spending*.28*g,SERVICES,.5);gp(pol.education_spending*.28*g,KNOWLEDGE,.5);gp((pol.police_spending+pol.administration)*.28*g,GOODS,.4);gp((pol.police_spending+pol.administration)*.28*g,SERVICES,.6);gp(pol.infrastructure*g,CONSTRUCTION,.75);gp(pol.infrastructure*g,GOODS,.15);gp(pol.infrastructure*g,KNOWLEDGE,.1);gp(pol.rnd_spending*g,KNOWLEDGE,1);{int pr=0;for(auto&p:P)pr+=p.alive&&p.prisonM>0;double c=pr*avgWage*1.1;gp(c,SERVICES,.7);gp(c,GOODS,.3);} // a prison place costs about a worker's pay
 for(int s=0;s<NP;s++)Dn[s]+=gb[s];
 // housing projects
 for(auto&p:proj){double x=p.paid<p.cost?min(p.cost-p.paid,p.cost/6):0;if(!p.pub)x=H[p.owner].alive?min(x,max(0.0,H[p.owner].cash)):0;p.plan=x;Dn[CONSTRUCTION]+=x;}
 // exports
 double open=pol.trade_openness*tradeShock;double xd[NP];for(int s=0;s<NP;s++){double pf=Pw*fx*(s==ENERGY?energyShock:1);xd[s]=worldX*fx*expShare[s]*open*std::pow(clamp(pf/P_s[s],.2,5),par.trade_elasticity);Dn[s]+=xd[s];}
 // clear each market
 vector<vector<int>> by(NP);for(int i=0;i<(int)F.size();i++)if(F[i].alive&&!F[i].pub){F[i].sales=F[i].dem=0;by[F[i].sector].push_back(i);}
 firmPay.assign(F.size(),0);unmet=0;double emis=0,eq=0,egr=0;
 for(int s=0;s<NP;s++){bool trad=s!=SERVICES&&s!=CONSTRUCTION;double Pf=Pw*fx*(1+pol.tariff)*(s==ENERGY?energyShock+.9*pol.carbon_tax:1);static const double ks[NP]={1,1.1,1.1,1.4,0,0,.6};
  double m=trad?clamp(par.import_share*open*ks[s]*std::pow(clamp(P_s[s]/Pf,.2,5),par.trade_elasticity),0,.92*min(1.0,open)):0;double dom=Dn[s]*(1-m),imp=Dn[s]*m;double left=dom;double qs=0,paid=0;
  for(int r=0;r<4&&left>1e-6*Dn[s]&&left>0;r++){double wt=0;for(int i:by[s]){Firm&f=F[i];if(f.inv>1e-9)wt+=std::pow(max(f.qcap,1e-6),.94)*std::pow(f.price/P_s[s],-par.price_elasticity);}if(wt<=0)break;double nl=0;for(int i:by[s]){Firm&f=F[i];if(f.inv<=1e-9)continue;double b=left*std::pow(max(f.qcap,1e-6),.94)*std::pow(f.price/P_s[s],-par.price_elasticity)/wt;double q=b/f.price;if(r==0)f.dem=q;double x=min(q,f.inv);f.inv-=x;f.sales+=x;f.cash+=x*f.price;firmPay[i]+=x*f.price;qs+=x;paid+=x*f.price;nl+=(q-x)*f.price;}left=nl;}
  if(left>0&&trad){double ex=left*min(.8,.6*open);imp+=ex;left-=ex;}
  double got=paid+imp;phi[s]=Dn[s]>0?min(1.0,got/Dn[s]):1;double net=imp/(1+pol.tariff);if(s==ENERGY){double ct=net*(.9*pol.carbon_tax/(energyShock*1+.9*pol.carbon_tax+1e-9));tax(govSink,ct);fl.taxOther+=ct;net-=ct;}NFA-=net;fl.M+=net;double tf=imp-imp/(1+pol.tariff);tax(govSink,tf);fl.taxOther+=tf;double qi=imp/Pf;if(qs+qi>1e-9)Pbuy[s]=got/(qs+qi);unmet+=left;
  double np=0,nw=0;for(int i:by[s]){np+=F[i].price*max(F[i].sales,1e-6);nw+=max(F[i].sales,1e-6);}if(nw>0)P_s[s]=np/nw;
  if(s==ENERGY){for(int i:by[s]){double q=F[i].sales;eq+=q;egr+=q*F[i].green;double fo=q*(1-F[i].green);fossil=max(0.0,fossil-fo);double exs=Dn[s]>0?xd[s]/Dn[s]:0;emis+=fo*(1-exs);}emis+=qi*.9;eq+=qi;egr+=qi*.1;}}
 fl.emis=emis;greenShare=eq>0?egr/eq:greenShare;
 // buyers pay for what was delivered
 for(auto&h:H)if(h.alive)for(int s=0;s<NP;s++){double x=h.bud[s]*phi[s];double v=x*pol.vat*(s==FOOD?.5:1);h.cash-=x+v;tax(govSink,v*evade());h.cash+=v*(1-evade());fl.taxCons+=v*evade();fl.C+=x+v*evade();}
 for(auto&f:F)if(f.alive&&!f.pub){double k=0,in=0;for(int j=0;j<NP;j++){double a=f.bud[j]*phi[j],b=f.ibud[j]*phi[j];f.inp[j]+=a/max(1e-9,Pbuy[j]);in+=a;f.cash-=a+b;k+=b;fl.I+=b;}f.inCost=in;f.capBuy=k/max(1e-9,Pk);f.K+=f.capBuy;}
 double gi=0;for(int s=0;s<NP;s++){double x=gb[s]*phi[s];govPay(fl.sOth,x);fl.Gc+=x;(void)gi;}KG=KG*(1-.0035)+pol.infrastructure*g*phi[CONSTRUCTION]/max(1e-9,P_s[CONSTRUCTION]);KGref*=1+.0*1/12+par.tfp_growth/12;
 for(auto&p:proj)if(p.plan>0){double x=p.plan*phi[CONSTRUCTION];p.paid+=x;fl.I+=x;if(p.pub){govPay(fl.sOth,x);fl.I-=x;fl.Gc+=x;}else H[p.owner].cash-=x;}
 for(int s=0;s<NP;s++){double x=xd[s]*phi[s];NFA+=x;fl.X+=x;}
 double bal=(fl.X-fl.M)/max(1.0,fl.X+fl.M);fx*=1-.035*bal;fx=clamp(fx,1e-6,1e6);
 // consumer prices
 double nc=.15*(1+.5*pol.vat)*P_s[FOOD]+.06*(1+pol.vat)*P_s[ENERGY]+.25*(1+pol.vat)*P_s[GOODS]+.41*(1+pol.vat)*P_s[SERVICES]+.13*(1+pol.vat)*P_s[KNOWLEDGE];if(cpiN<=0)cpiN=nc;cpi=nc/cpiN;cpiH.push_back(cpi);size_t n=cpiH.size();if(n>12)infl=cpiH[n-1]/cpiH[n-13]-1;
}
double Pbuy[NP]={1,1,1,1,1,1,1};double cpiN=0;vector<double> cpiH;int failN=0;

void settleFirms(){
 double lr=loanRate()/12;double Pk=.4*P_s[CONSTRUCTION]+.4*P_s[GOODS]+.2*P_s[KNOWLEDGE];double pool=0;double sTot[NP]={0};for(auto&f:F)if(f.alive&&!f.pub)sTot[f.sector]+=f.sales;double sp[NP]={0};int sn[NP]={0};
 for(int i=0;i<(int)F.size();i++){Firm&f=F[i];if(!f.alive||f.pub)continue;int s=f.sector;double rev=firmPay[i];double intr=f.loan*lr;f.cash-=intr;bankE+=intr;double di=max(0.0,rate-.012)/12*max(0.0,f.cash);f.cash+=di;bankE-=di;
  double dep=par.depreciation*f.K;f.K-=dep;double roy=0;if(s==ENERGY||s==MATERIALS){roy=rev*pol.resource_royalty*evade()*(s==ENERGY?1-f.green:1);f.cash-=roy;tax(govSink,roy);fl.taxOther+=roy;}
  double exC=0;if(s==ENERGY){double fo=1-f.green;double ct=pol.carbon_tax*fo*f.sales*cpiRel();f.cash-=ct;tax(govSink,ct);fl.taxOther+=ct;exC=fo*(pol.carbon_tax*cpiRel()+(fossilCost()-pol.carbon_tax-1)*.35*f.price)+f.green*(greenCost()-1)*.35*f.price;double gs=clamp(logis((fossilCost()-greenCost())*4.5),.02,.985);f.green+=.012*(gs-f.green);}
  double std_=pol.emission_standard*(s==GOODS||s==MATERIALS||s==ENERGY?.03:0);
  double inU=0;for(int j=0;j<NP;j++)inU+=IO[s][j]*(j==ENERGY?f.eInt:1)*P_s[j];if(IO[s][ENERGY]>0){double t=std::pow(clamp(P_s[ENERGY]/cpi,.2,8),-par.energy_elasticity);f.eInt+=.03*(t-f.eInt);}
  double labor=f.wageBill*(1+pol.social_contributions);double profit=rev-labor-inU*f.sales-dep*Pk-intr-roy-exC*f.sales+di;f.profit=profit;f.profAvg+=.1*(profit-f.profAvg);
  // corporate tax and payout
  if(profit>0){double t=min(pol.corporate_tax*taxAdj,.95)*profit*evade();f.cash-=t;tax(govSink,t);fl.taxCorp+=t;}
  double am=min(f.loan,f.loan*.011);if(f.cash>am+.5*labor){f.cash-=am;f.loan-=am;}
  double keep=1.6*labor+1.2*inU*f.q;double ex=f.cash-keep;if(ex>0){double dv=ex*(f.K<.93*f.Kwant?.12:.40);f.cash-=dv;Household*o=f.owner>=0&&H[f.owner].alive?&H[f.owner]:nullptr;double t=dv*min(.6,(.5*(pol.income_tax_mid+pol.income_tax_top))*.55*taxAdj*evade());tax(govSink,t);fl.taxInc+=t;dv-=t;double own=o?.45*dv:0;if(o){o->cash+=own;o->divIn+=own;}pool+=dv-own;}
  // technology: random growth plus imitation of the sector frontier
  f.A*=std::exp(par.innovation_sd*Nn(i,9)-.5*sq(par.innovation_sd));f.A*=std::pow(1.0/f.A,.008*(1+.5*pol.antitrust));f.A=clamp(f.A,.2,6);
  // price
  double unitK=(dep*Pk+f.loan*.045/12)/max(1e-9,max(f.qcap,.8*f.q));double unitL=labor/max(1e-9,f.qcap);double share=sTot[s]>0?f.sales/sTot[s]:0;double mk=par.markup*(1+1.6*share*(1.25-pol.antitrust));f.markup+=.1*(mk-f.markup);double press=clamp((f.dem-f.sales)/max(1e-9,f.dem),0,.6)*.25;if(s!=SERVICES&&s!=CONSTRUCTION){double r=f.inv/max(1e-9,f.expD);press-=clamp((r-1.6)*.05,0,.08);}else press-=clamp((f.qcap-f.dem)/max(1e-9,f.qcap)-.12,0,.5)*.12;
  double tp=(inU+exC+(unitL+unitK)*(1+f.markup))*(1+std_)*(1+press);if((s==ENERGY||s==MATERIALS)&&pol.trade_openness*tradeShock>.3)tp=max(tp,.85*Pw*fx*(s==ENERGY?energyShock+pol.carbon_tax*(1-f.green):1)); // tradable commodities do not sell far below the world price, which creates resource rents
  tp=clamp(tp,f.price*.7,f.price*1.5);double gap=std::fabs(tp/f.price-1);if(U(i,10)<clamp(par.price_change_prob*(.6+7*gap),0,.9))f.price=tp;
  sp[s]+=profit/max(1.0,f.K*Pk);sn[s]++;
  if(f.w.empty()&&day-f.founded>720)f.distress+=2;if(f.cash<0){double cr=min(-f.cash+.3*labor,max(0.0,f.K*Pk*.8-f.loan));if(cr>0&&bankE>0&&f.profAvg>-labor*.25){f.loan+=cr;f.cash+=cr;f.distress=max(0,f.distress-1);}else{double own=f.owner>=0&&H[f.owner].alive?min(-f.cash+.2*labor,max(0.0,H[f.owner].cash)*.15):0;if(own>-f.cash*.8&&f.profAvg>-labor*.5){H[f.owner].cash-=own;f.cash+=own;}else f.distress++;}}else if(f.distress>0)f.distress--;
  if(f.distress>12||(f.K<W0*2&&f.cash<0))failFirm(i);}
 // dividends of the pooled share fund go to all shareholders
 fundPool+=pool;double pay=fundPool;fundPool=0;for(auto&h:H)if(h.alive){double x=pay*h.shares/sharesTot;h.cash+=x;h.capInc=h.divIn+x+h.rentIn*.8;h.market0=h.market+h.divIn+x+h.rentIn;h.divIn=h.rentIn=0;}else{h.divIn=h.rentIn=0;}
 // entry: enterprising people found firms where returns are high
 int nf=0;for(auto&f:F)nf+=f.alive&&!f.pub;int pe=0;for(auto&f:F)if(f.alive&&!f.pub)pe+=(int)f.w.size();double nT=pe/8.0;double want=(nT*.10+.22*max(0.0,nT-nf))/12*(.6+.8*confidence)*(.5+.6*pol.property_rights);int ne=(int)std::floor(want+rng.u());for(int k=0;k<ne;k++){int best=-1;double bs=-1e9;for(int t=0;t<30;t++){int id=rng.i((int)P.size());Person&p=P[id];if(!p.alive||p.prisonM>0)continue;double a=age(p);if(a<22||a>62)continue;double sc=.5*p.t[RISK]+.4*p.t[OPEN]+.3*p.t[COG]+.35*std::log(max(1.0,H[p.hh].cash)/W0)+rng.u();if(sc>bs){bs=sc;best=id;}}if(best<0)break;
  int s=0;double bv=-1e9;for(int j=0;j<NP;j++){double v=(sn[j]?sp[j]/sn[j]:.02)*30+(1-phi[j])*4+.9*rng.n()*.5+std::log(max(1e-6,Dn[j]/max(1.0,GDPm)))*.35;if(v>bv){bv=v;s=j;}}foundFirm(best,s);}
 // strikes
 if(pol.union_power>0&&infl>.06&&rng.u()<pol.union_power*.3){vector<int> c;for(int i=0;i<(int)F.size();i++)if(F[i].alive&&!F[i].pub&&F[i].w.size()>15)c.push_back(i);if(!c.empty()){int i=c[rng.i((int)c.size())];F[i].strikeM=1;F[i].wageLvl*=1.03;say(3,"Strike over pay at a "+string(SECN[F[i].sector])+" firm in "+T[F[i].town].name,F[i].town);}}
}
double fundPool=0;double cpiRel()const{return Pw*fx;}
int foundFirm(int pid,int s){Person&p=P[pid];Household&h=H[p.hh];double put=clamp(h.cash*.5,0,48*W0*cpi*2);double K=(20+30*rng.u())*W0;double Pk=max(.05,cpi);double cost=K*Pk;double ln=max(0.0,cost*.8-put*.8);int id=newFirm(s,p.town,p.hh,K,std::exp(.10*rng.n()+.04*p.t[COG]),false);Firm&f=F[id];
 // the founder's money and a bank loan buy second-hand capital: the sale proceeds go to the shareholders' pool
 h.cash-=put;f.cash=put;f.loan=ln;f.cash+=ln;double spend=min(f.cash*.6,cost);f.cash-=spend;fundPool+=spend;f.price=P_s[s];f.wageLvl=wageIdx;double y=Abase[s]*tfp*std::pow(K,par.capital_share)*std::pow(K/(48*W0),1-par.capital_share);f.expD=y*1.1;f.dem=f.expD;f.qcap=y;f.Leff=0;for(int j=0;j<NP;j++)f.inp[j]=0;hire(pid,id);log(pid,E_FOUNDED,id);if(rng.u()<.25)say(3,nameOf(pid)+" founded a "+string(SECN[s])+" firm in "+T[p.town].name,p.town);return id;}
void failFirm(int i){Firm&f=F[i];if(!f.alive)return;while(!f.w.empty())fire(f.w.back());double rec=min(max(0.0,f.cash),f.loan);f.cash-=rec;f.loan-=rec;bankE-=f.loan;f.loan=0;if(f.cash>0){if(f.owner>=0&&H[f.owner].alive)H[f.owner].cash+=f.cash;else{govB-=f.cash;}f.cash=0;}else{bankE+=f.cash;f.cash=0;}
 // surviving capital is absorbed by a competitor, which pays the bank for it
 double K=f.K*.85;for(int rnd=0;rnd<4&&K>W0;rnd++){int best=-1;double bc=0;for(int t=0;t<40;t++){int c=rng.i((int)F.size());if(c!=i&&F[c].alive&&!F[c].pub&&F[c].sector==f.sector&&F[c].cash*(F[c].Kwant>F[c].K?2:1)>bc){bc=F[c].cash*(F[c].Kwant>F[c].K?2:1);best=c;}}if(best<0)break;double pr=min(K*cpi*.35,F[best].cash*.4);F[best].cash-=pr;bankE+=pr;double got=pr/max(1e-9,cpi*.35);F[best].K+=got;K-=got;}
 f.alive=false;B[f.bld].vacant=true;B[f.bld].firm=-1;fl.fails++;if(f.owner>=0&&H[f.owner].alive&&!H[f.owner].mem.empty())log(H[f.owner].mem[0],E_BANKRUPT,i);}

// ---- housing
double basePrice(int t)const{return 46*W0*priceBasis()*T[t].hpi;}
double priceBasis()const{return .5*wageIdx/W0+.5*P_s[CONSTRUCTION];}
double valueOf(const Dwelling&d)const{return basePrice(d.town)*d.quality;}
double rentOf(const Dwelling&d)const{double r=46*W0*priceBasis()*d.quality*.0046*(d.owner<0?.6:std::pow(T[d.town].hpi,1-.8*pol.rent_control));return r;}
int addDwelling(int town,int owner,float q){int b=-1;bool ap=rng.u()<(town==0?.62:.35);if(ap){for(size_t i=0;i<B.size();i++)if(B[i].type==B_APART&&B[i].town==town&&B[i].occ<B[i].cap){b=(int)i;break;}if(b<0){b=addBuilding(town,B_APART,T[town].r*(.18+.35*rng.u()),town==0?12:8);B[b].floors=town==0?4+rng.i(3):3;}}
 else b=addBuilding(town,B_HOUSE,T[town].r*(.35+.65*rng.u()),1);B[b].occ++;Dwelling d;d.bld=b;d.town=town;d.owner=owner;d.quality=q;D.push_back(d);return (int)D.size()-1;}
void settle(int hh,int dw){Household&h=H[hh];if(h.dwelling>=0)D[h.dwelling].hh=-1;h.dwelling=dw;if(dw>=0){D[dw].hh=hh;h.town=D[dw].town;for(int m:h.mem)P[m].town=h.town;}h.arrears=0;}
void movePerson(int pid,int town){Person&p=P[pid];int hh=p.hh;Household&h=H[hh];if(town==p.town)return;bool dep=false;for(int m:h.mem)if(m!=pid&&(age(P[m])<18||m==p.partner))dep=true;
 int home=hh;if(!dep&&h.mem.size()>1){home=splitOff(pid);}int dw=findDwelling(town,H[home].perm+avgWage*.3);settle(home,-1);H[home].town=town;for(int m:H[home].mem){P[m].town=town;if(m!=pid&&P[m].employer>=0&&F[P[m].employer].town!=town){leaveJob(m);P[m].status=UNEMPLOYED;P[m].benefitLeft=(int)pol.benefit_months;}}
 if(dw>=0)settle(home,dw);log(pid,E_MOVED,town);}
int findDwelling(int town,double inc){int best=-1;double bv=-1e9;for(int i=0;i<(int)D.size();i++)if(D[i].hh<0&&D[i].town==town){double r=rentOf(D[i]);double v=D[i].quality-3*max(0.0,r-.4*inc)/max(1.0,inc);if(v>bv){bv=v;best=i;}}return best;}
void housingMonth(){
 vector<int> vac(T.size(),0),need(T.size(),0),tot(T.size(),0);for(auto&d:D){tot[d.town]++;if(d.hh<0)vac[d.town]++;}
 for(int hi=0;hi<(int)H.size();hi++){Household&h=H[hi];if(!h.alive)continue;
  if(h.dwelling>=0){Dwelling&d=D[h.dwelling];bool own=d.owner==hi;if(h.arrears>(own?9:5)){log(h.mem[0],E_EVICTED);if(own){sellDwelling(h.dwelling);}settle(hi,-1);}
   else if(own){double t=valueOf(d)*pol.property_tax/12;t=min(t,max(0.0,h.cash));h.cash-=t;tax(govSink,t);fl.taxOther+=t;}
   else if(!own&&U(hi,20)<.035&&d.owner>=0){double v=valueOf(d);double can=h.perm*52;if(v<can+h.cash*.7&&h.cash>v*.09){double dn=min(h.cash*.7,v*.4);dn=max(dn,v*.08);double mo=v-dn;h.mortgage+=mo;h.cash+=mo;h.cash-=v;Household&o=H[d.owner];if(o.alive){o.cash+=v;double rp=min(o.mortgage,o.cash*.5);o.mortgage-=rp;o.cash-=rp;}else govB-=v;d.owner=hi;log(h.mem[0],E_BOUGHT);}}
  }
  if(h.dwelling<0){need[h.town]++;int dw=findDwelling(h.town,h.perm);if(dw>=0&&(rentOf(D[dw])<max(.55*h.perm,pol.social_floor*avgWage*.6)||U(hi,21)<.1)){settle(hi,dw);need[h.town]--;}}}
 for(size_t t=0;t<T.size();t++){double vr=(vac[t]-need[t])/max(1.0,(double)tot[t]);double g=clamp((.045-vr)*.12,-.012,.02)-.006*(T[t].hpi-1)-.05*(rate-infl-.015)/12;T[t].hpi=clamp(T[t].hpi*(1+g*(1-.4*pol.rent_control)),.35,5);
  int pipe=0;for(auto&p:proj)if(p.town==(int)t)pipe++;double q=.95;double cost=30*W0*P_s[CONSTRUCTION]*q;double price=basePrice((int)t)*q;double short_=.05*tot[t]+need[t]-vac[t]-pipe;
  if(short_>0){int k=(int)std::floor(min(short_*.10,tot[t]*.006+.5)+rng.u());for(int z=0;z<k;z++){if(rng.u()<pol.public_housing){proj.push_back({-1,(int)t,cost,0,true});continue;}if(rng.u()>clamp((price/cost-.95)*2.0,0,1)*(1-.5*pol.rent_control))continue;int b=-1;double bc=0;for(int tr=0;tr<40;tr++){int c=rng.i((int)H.size());if(H[c].alive&&H[c].cash+H[c].perm*8>bc){bc=H[c].cash+H[c].perm*8;b=c;}}if(b<0||bc<cost*.35)continue;double ln=cost*.7;H[b].mortgage+=ln;H[b].cash+=ln;proj.push_back({b,(int)t,cost,0,false});}}}
 for(size_t i=0;i<proj.size();){auto&p=proj[i];if(p.paid>=p.cost*.999||(!p.pub&&!H[p.owner].alive)){if(p.paid>=p.cost*.5)addDwelling(p.town,p.pub?-1:(H[p.owner].alive?p.owner:-1),(float)(.8+.5*rng.u()));proj[i]=proj.back();proj.pop_back();}else i++;}
}
void sellDwelling(int di){Dwelling&d=D[di];double v=valueOf(d)*.85;int b=-1;double bc=v*.2;for(int t=0;t<60;t++){int c=rng.i((int)H.size());if(H[c].alive&&c!=d.owner&&H[c].cash>bc){bc=H[c].cash;b=c;}}int o=d.owner;if(b>=0){double pay=min(v,H[b].cash*.6);double mo=v-pay;H[b].mortgage+=mo;H[b].cash+=mo-v;if(o>=0){H[o].cash+=v;}else govB-=v;d.owner=b;}else{govB+=v*.6;if(o>=0)H[o].cash+=v*.6;else govB-=v*.6;d.owner=-1;}
 if(o>=0){double r=min(H[o].mortgage,max(0.0,H[o].cash));H[o].mortgage-=r;H[o].cash-=r;if(H[o].mortgage>0){bankE-=H[o].mortgage;H[o].mortgage=0;}}}

void bankAndTreasury(){
 double br=rate+.004+.02*max(0.0,debtRatio()-1.0);double bi=govB*br/12;govPay(fl.sInt,bi);bankE+=bi;double fi=NFA*rate/12*.5;NFA+=fi;bankE+=fi;
 double ln=0;for(auto&h:H)ln+=h.mortgage+h.loan;for(auto&f:F)ln+=f.loan;privDebt=ln;
 double tgt=(pol.capital_requirement+.03)*(ln+max(0.0,govB)*.2);if(bankE>tgt){double x=(bankE-tgt)*.12;bankE-=x;double t=x*pol.corporate_tax*.7;tax(govSink,t);fl.taxCorp+=t;fundPool+=x-t;}
 if(bankE<.015*ln){double need=.05*ln-bankE;govB+=need;bankE+=need;fl.spend+=need;if(day-lastBail>720){lastBail=day;say(2,"Banking crisis: the state recapitalises the banks");confidence*=.6;}}
 // wealth tax, once a month in twelfths; wealth is measured for statistics too
 double thr=20*12*avgWage;vector<double> eqv(H.size(),0);double fv=0;double Pk=cpi;for(auto&f:F)if(f.alive&&!f.pub){double e=max(0.0,f.K*Pk+f.inv*f.price+f.cash-f.loan);if(f.owner>=0)eqv[f.owner]+=e*.45;fv+=e*(f.owner>=0?.55:1);}
 fv+=max(0.0,bankE);for(auto&d:D)if(d.owner>=0)eqv[d.owner]+=valueOf(d);
 for(size_t i=0;i<H.size();i++){Household&h=H[i];if(!h.alive)continue;h.wealth=h.cash+eqv[i]+fv*h.shares/sharesTot-h.mortgage-h.loan;if(pol.wealth_tax>0&&h.wealth>thr){double t=min((h.wealth-thr)*pol.wealth_tax/12*evade(),max(0.0,h.cash*.5));h.cash-=t;tax(govSink,t);fl.taxOther+=t;}}
 double gdp=fl.C+fl.I+fl.Gc+fl.X-fl.M+fl.rent;GDPlast=gdp;GDPm+=.12*(gdp-GDPm);double real=gdp/deflator();GDPmReal+=.25*(real-GDPmReal);
 // fiscal rule
 defEMA+=.08*((fl.spend-fl.rev)/max(1.0,GDPm)-defEMA);double dr=debtRatio();if(pol.fiscal_rule>0){double want=clamp(1+pol.fiscal_rule*(1.6*(dr-pol.debt_target)+2.2*(defEMA-.02-.6*(unemp-par.natural_unemployment))),.2,2.2);
  // taxes move first; when they reach their political limits, spending follows
  taxAdj+=.02*(clamp(want,.65,1.35)-taxAdj);spendAdj+=.02*(clamp(want>1.35?1-(want-1.35)*.9:want<.65?1+(.65-want)*1.6:1,.5,1.7)-spendAdj);}else{taxAdj+=.03*(1-taxAdj);spendAdj+=.03*(1-spendAdj);}
 if(dr>2.6&&crisisM==0){crisisM=36;double hc=.45*govB;govB-=hc;bankE-=hc;say(2,"Sovereign default: the state cannot service its debt");confidence*=.4;approval*=.5;}if(crisisM>0)crisisM--;
}
double spendAdj=1;double defEMA=.02,privDebt=0,GDPlast=0;int lastBail=-100000;double deflator()const{return .6*cpi+.25*wageIdx/W0/tfp+.15*P_s[CONSTRUCTION];}double debtRatio()const{return govB/max(1.0,GDPm*12);}
