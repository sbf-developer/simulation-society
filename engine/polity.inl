// Crime and justice, opinions, elections, protest, environment, shocks, directed people. Included inside struct Sim.
double giniY=.3;
void crimeMonth(){
 double cops=0,adm=0;for(auto&f:F)if(f.alive){if(f.sector==POLICE)cops+=f.Leff;if(f.sector==ADMIN)adm+=f.Leff;}double pr=cops/max(1.0,popNow*.0058*max(.3,effAvg));policeQ=clamp(pr,.02,6);justiceQ=clamp(adm/max(1.0,popNow*.019*max(.3,effAvg)),.1,3);
 double det=std::pow(policeQ,-par.crime_police_elasticity)*std::pow(max(.1,pol.sentence_severity),-par.crime_severity_elasticity);
 for(int i=0;i<(int)P.size();i++){Person&p=P[i];if(!p.alive)continue;double a=age(p);if(p.prisonM>0){if(--p.prisonM==0){log(i,E_RELEASED);p.status=p.enrolled?STUDENT:UNEMPLOYED;p.benefitLeft=0;p.stress=min(1.f,p.stress+.1f);}continue;}if(a<13||a>75)continue;
  double ac=a<19?(a-12)/7:std::exp(-(a-19)*.052);double x=-.55*p.t[CONS]-.35*p.t[AGRE]+.25*p.t[RISK]-.2*p.t[COG]-.2*p.t[PATI]+par.crime_poverty*clamp(-p.incomeZ,-1.5,2.5)+(p.status==UNEMPLOYED?.4:0)+(p.enrolled?-.35:0)+(p.partner>=0?-.35:0)+(p.convictions?.95-.6*pol.rehabilitation:0)+.8*(giniY-.3)*2-1.0*(p.trust-.5)+(H[p.hh].hungry?.6:0);
  int bad=0;for(int f:p.friends)if(f>=0&&P[f].convictions)bad++;x+=.22*bad;double h=.0088*par.crime_base*ac*(p.sex?.38:1.5)*std::exp(x)*det;if(U(i,80)>h)continue;
  commit(i);}
}
void commit(int i){Person&p=P[i];bool vio=U(i,81)<.14+.05*clamp(-p.t[AGRE],-1,2);fl.crimes++;p.crimes++;if(vio)fl.violent++;if(p.crimes<4)log(i,E_CRIME);int v=-1;for(int k=0;k<20;k++){int c=rng.i((int)P.size());if(P[c].alive&&c!=i&&P[c].town==p.town&&P[c].hh!=p.hh){v=c;break;}}
 if(v>=0){Person&q=P[v];q.stress=min(1.f,q.stress+(vio?.22f:.08f));q.trust=max(0.f,q.trust-.02f);log(v,E_VICTIM);if(vio){q.health=max(.05f,q.health-(float)(.05+.12*rng.u()));if(rng.u()<.0035)kill(v);}else if(H[q.hh].alive&&p.hh>=0){double t=min(max(0.0,H[q.hh].cash)*.12,avgWage*(.1+.5*rng.u()));H[q.hh].cash-=t;H[p.hh].cash+=t;}}
 double pc=(vio?.40:.16)*std::pow(policeQ,.35)*std::min(1.2,.5+.5*justiceQ)*(1-.4*corruption*(p.incomeZ>1?1:.2));if(rng.u()<pc){fl.convict++;p.convictions++;log(i,E_ARREST);double m=(vio?7:2.2)*std::exp(.5*rng.n())*(1+.25*min(4,p.convictions-1))*pol.sentence_severity;if(rng.u()<(vio?.5:.13)&&m>=1&&age(p)>=15){p.prisonM=(int)max(1.0,m);if(age(p)>=pol.compulsory_age)p.enrolled=false;leaveJob(i);p.status=PRISON;}}}

void socialMonth(){ // incomes ranks, wellbeing, trust, opinions, ties
 vector<std::pair<double,int>> r;r.reserve(H.size());for(int i=0;i<(int)H.size();i++)if(H[i].alive&&!H[i].mem.empty())r.push_back({H[i].perm/H[i].eq,i});std::sort(r.begin(),r.end());size_t n=r.size();vector<float> z(H.size(),0);for(size_t k=0;k<n;k++){double q=(k+.5)/n;z[r[k].second]=(float)(4.91*(std::pow(q,.14)-std::pow(1-q,.14)));}double med=n?r[n/2].first:1;medInc=med;double real=std::log(max(.05,med/cpi/(W0*.72)));
 double tr=clamp((fl.crimes*12000.0/max(1,popNow)-45)/100,-.4,1.5);
 for(int i=0;i<(int)P.size();i++){Person&p=P[i];if(!p.alive)continue;double a=age(p);Household&h=H[p.hh];p.incomeZ+=(float)(.05*(z[p.hh]-p.incomeZ));if(a<16)continue;
  double st=.32+.05*p.t[NEUR]+(p.status==UNEMPLOYED?.14:0)+(h.arrears>1?.08:0)+(h.hungry?.15:0)+(h.dwelling<0?.15:0)+(p.prisonM?.2:0)-.04*clamp(p.incomeZ,-2,2)+.25*pol.lockdown*.6+(p.chronic?.05:0);p.stress+=(float)(.12*(clamp(st,0,1)-p.stress));
  int fr=0;for(int f:p.friends)fr+=f>=0&&P[f].alive;double hp=6.15+par.happiness_income*std::log(clamp(h.perm/h.eq/max(1.0,med),.1,20))+.22*real+(p.status==UNEMPLOYED?par.happiness_unemployment:0)+(p.partner>=0?.38:0)+2.2*(p.health-.82)-.36*p.t[NEUR]+.2*p.t[EXTR]+.09*(fr-3)+1.1*(p.trust-.5)-(h.hungry?.5:0)-(h.dwelling<0?.7:0)-(p.prisonM?1.5:0)-1.1*(p.stress-.33)-.6*(.25*pol.repression*2)+.25*(regime-.5)-.35*pol.lockdown;p.happy+=(float)(.15*(clamp(hp,0,10)-p.happy));
  double tt=.52+.09*p.t[AGRE]+.06*p.t[ALTR]-.30*(corruption-.25)-.35*(giniY-.30)-.06*tr+.015*(p.edu-12)+(p.status==UNEMPLOYED?-.03:0);p.trust+=(float)(.018*(clamp(tt,0,1)-p.trust));
  // opinion dynamics: bounded confidence among friends, self-interest, media
  int f=p.friends[(int)(U(i,90)*8)];if(f>=0&&P[f].alive&&age(P[f])>=16){Person&q=P[f];double de=q.ideoE-p.ideoE,ds=q.ideoS-p.ideoS;double d=std::sqrt(de*de+ds*ds);if(d<par.opinion_epsilon*(1+.15*p.t[OPEN])){p.ideoE+=(float)(par.opinion_mu*de);p.ideoS+=(float)(par.opinion_mu*ds);}else if(U(i,91)<pol.media_polarization*.5){p.ideoE-=(float)(par.opinion_mu*.25*de/d);p.ideoS-=(float)(par.opinion_mu*.25*ds/d);}}
  double te=.13*p.incomeZ-.12*p.t[ALTR]+.75*(Uc(i,95)*2-1)*(.6+.55*pol.media_polarization)-(p.status==UNEMPLOYED?.12:0),ts=-.15*p.t[OPEN]+.09*p.t[CONS]-.028*(p.edu-12.5)+.004*(a-45)+.65*(Uc(i,96)*2-1)*(.6+.55*pol.media_polarization)+.12*tr;p.ideoE+=(float)(.016*(te-p.ideoE)+.012*Nn(i,92));p.ideoS+=(float)(.016*(ts-p.ideoS)+.012*Nn(i,93));p.ideoE=(float)clamp(p.ideoE,-1,1);p.ideoS=(float)clamp(p.ideoS,-1,1);
  if(U(i,94)<.03)befriend(i,pickFriend(i));for(int k=0;k<8;k++)if(p.friends[k]>=0&&(!P[p.friends[k]].alive||U(i,97+k)<(P[p.friends[k]].town!=p.town?.03:.004)))p.friends[k]=-1;}
}
double medInc=1;
void initGovernment(){govE=0;govS=0;for(auto&p:P)if(p.alive&&age(p)>=18)choose(p,(int)(&p-&P[0]));double c[5]={0};int n=0;for(auto&p:P)if(p.alive&&age(p)>=18){c[p.party]++;n++;}for(int k=0;k<5;k++)parties[k].share=parties[k].seats=c[k]/max(1,n);form(false);regime=pol.democracy;corruption=clamp(.95-.95*pol.anti_corruption,.05,.9);}
void choose(Person&p,int id){double bv=-1e9;double g=clamp((growthY-par.tfp_growth)*8-(unemp-par.natural_unemployment)*5-max(0.0,infl-.03)*3,-1.5,1.5);for(int k=0;k<5;k++){double v=-3.6*(sq(p.ideoE-parties[k].e)+.9*sq(p.ideoS-parties[k].s))+(p.party==k?.7:0)+(k==leadParty?par.economic_voting*g*.5+.35*(p.happy-6.3):0)+.55*-std::log(-std::log(clamp(U(id,100+k),1e-9,1-1e-9)));if(v>bv){bv=v;p.party=(uint8_t)k;}}}
void form(bool announce){int l=0;for(int k=1;k<5;k++)if(parties[k].seats>parties[l].seats)l=k;leadParty=l;vector<int> in={l};double s=parties[l].seats;while(s<=.5){int b=-1;double bd=1e9;for(int k=0;k<5;k++)if(std::find(in.begin(),in.end(),k)==in.end()&&parties[k].seats>.03){double d=std::hypot(parties[k].e-parties[l].e,parties[k].s-parties[l].s);if(d<bd){bd=d;b=k;}}if(b<0)break;in.push_back(b);s+=parties[b].seats;}double e=0,q=0,w=0;string nm;for(int k:in){double x=parties[k].seats*(k==l?1.4:1);e+=x*parties[k].e;q+=x*parties[k].s;w+=x;nm+=(nm.empty()?"":" + ")+string(parties[k].name);}govE=e/max(w,1e-9);govS=q/max(w,1e-9);coalition=nm;if(announce){char b[200];snprintf(b,200,"Election: %s wins with %.0f%% of the vote. Government: %s. Turnout %.0f%%",parties[l].name,parties[l].share*100,nm.c_str(),turnout*100);say(5,b);}}
string coalition;double growthY=.015;
void election(){double c[5]={0};int n=0,el=0;for(int i=0;i<(int)P.size();i++){Person&p=P[i];p.voted=false;if(!p.alive||age(p)<pol.voting_age||p.prisonM)continue;el++;choose(p,i);double pt=logis(-.05+.026*(min(age(p),72.0)-40)+.16*(p.edu-12)+1.4*(p.trust-.45)+.25*p.t[CONS]+.15*clamp(p.incomeZ,-2,2)+.8*(std::hypot(p.ideoE,p.ideoS)-.3)+.75-(p.immigrant?1.0:0));if(U(i,110)<pt){p.voted=true;c[p.party]++;n++;}}
 turnout=n/max(1.0,(double)el);double tot=0;for(int k=0;k<5;k++){double s=c[k]/max(1,n);if(regime<.5&&k==leadParty)s=s*(.5+regime)+(1-(.5+regime))*1.0;parties[k].share=s;tot+=s;}for(auto&p:parties){p.share/=tot;p.seats=p.share<.04?0:p.share;}double st=0;for(auto&p:parties)st+=p.seats;for(auto&p:parties)p.seats/=max(st,1e-9);form(true);
 for(int k=0;k<5;k++){double e=0,s=0;int m=0;for(auto&p:P)if(p.alive&&p.voted&&p.party==k){e+=p.ideoE;s+=p.ideoS;m++;}if(m>10){parties[k].e+=.12*(e/m*1.25-parties[k].e);parties[k].s+=.12*(s/m*1.25-parties[k].s);}}nextElection=day+(int)(pol.election_years*360);}
void electedRule(){struct L{const char*n;double e,s;};static const L l[]={{"income_tax_top",-.16,0},{"income_tax_mid",-.05,0},{"corporate_tax",-.08,0},{"wealth_tax",-.015,0},{"inheritance_tax",-.15,0},{"unemployment_benefit",-.18,0},{"social_floor",-.07,0},{"child_benefit",-.02,.02},{"pension_rate",-.04,.05},{"health_spending",-.016,0},{"education_spending",-.012,-.006},{"childcare",-.25,-.25},{"min_wage",-.12,0},{"labor_protection",-.25,0},{"union_power",-.25,0},{"police_spending",.001,.006},{"sentence_severity",.3,1.1},{"rehabilitation",-.15,-.3},{"immigration",0,-.004},{"carbon_tax",-.5,-.5},{"renewable_subsidy",-.2,-.25},{"land_protection",-.2,-.2},{"public_housing",-.25,0},{"tariff",-.02,.06},{"trade_openness",.1,-.2},{"press_freedom",0,-.12},{"repression",0,.15},{"anti_discrimination",-.15,-.3},{"antitrust",-.2,0},{"rent_control",-.25,0}};
 for(auto&x:l){for(int i=0;i<NPOL;i++)if(!strcmp(POLREG[i].name,x.n)&&!locked[i]){double*p=reinterpret_cast<double*>(&pol)+i;double tg=clamp(POLREG[i].def+1.5*(x.e*govE+x.s*govS)+max(0.0,x.n[0]=='c'&&x.n[2]=='r'?.1:0.0),POLREG[i].lo,POLREG[i].hi);*p+=.035*(tg-*p);}}}
void politicsMonth(){
 double cT=clamp(.95-.95*pol.anti_corruption+.12*(.9-pol.press_freedom)+.15*(1-regime)-.05,.03,.95);corruption+=.015*(cT-corruption);regime+=.05*(pol.democracy*(.6+.4*pol.press_freedom)/.96-regime);regime=clamp(regime,0,1);
 size_t n=hist.size();if(n>13){growthY=hist[n-1][M_growth];}
 double cb=clamp(.5+4*(growthY-par.tfp_growth)-1.8*(unemp-par.natural_unemployment)-1.5*max(0.0,infl-.04),.05,.95);confidence+=.07*(cb-confidence);
 double g=clamp((growthY-par.tfp_growth)*7-(unemp-par.natural_unemployment)*6-max(0.0,infl-.03)*5,-2,2);int ad=0,ap=0,act=0;double cops=policeQ*.0058*popNow;double lastAct=max(1.0,(double)protesters);
 for(int i=0;i<(int)P.size();i++){Person&p=P[i];p.protest=false;if(!p.alive||age(p)<16||p.prisonM)continue;ad++;double d=std::hypot(p.ideoE-govE,p.ideoS-govS);double s=.55*(p.happy-6.4)+g-1.5*(d-.55)-1.1*(corruption-.25)*pol.press_freedom+1.0*(p.trust-.5)-.12;double pa=logis(s);bool yes=Uc(i,120)*.7+U(i,121)*.3<pa;ap+=yes;
  const Household&h=H[p.hh];double hard=clamp(.27-.14*p.incomeZ+(p.status==UNEMPLOYED?.2:0)+(h.hungry?.3:0)+(h.dwelling<0?.25:0)-.08*(p.happy-6.2)+2.0*max(0.0,infl-.08),0,1);double leg=clamp(.30+.62*approval+.22*regime-.20*(corruption-.2)+(yes?.08:-.06),0,.97);double G_=hard*(1-leg);p.griev=(float)G_;double R=Uc(i,122)*(1-.12*p.t[RISK]);double ar=1-std::exp(-par.repression_k*std::floor(cops*(1+2*pol.repression)/lastAct*10)/10);double act_=G_-R*ar*(.55+1.1*pol.repression);
  double soc=0;for(int f:p.friends)if(f>=0&&P[f].griev>.15)soc+=.006;if(act_+soc>par.protest_threshold+.05&&U(i,123)<.55*std::exp(-.02*max(0.0,age(p)-25))){act++;p.protest=true;}}
 approval+=.3*(ap/max(1.0,(double)ad)-approval);protesters=act;double sh=act/max(1.0,(double)ad);
 if(revoltM<0)revoltM++;else if(sh>par.revolt_share)revoltM++;else revoltM=max(0,revoltM-1);if(sh>.015&&rng.u()<.12){char b[160];snprintf(b,160,"%d people protest across the country",act);say(5,b);}
 if(revoltM>=4){revoltM=-30;if(regime>.5){say(5,"Mass protest brings the government down: early elections");nextElection=day;for(auto&p:P)if(p.party==leadParty&&rng.u()<.4)p.party=(uint8_t)rng.i(5);}else{bool dem=rng.u()<.45+.3*(1-pol.repression);pol.democracy=dem?.85:.15;pol.press_freedom=dem?.8:.2;pol.repression=dem?.2:.6;say(5,dem?"Revolution: the regime falls and free elections are called":"Coup: a new junta takes power");nextElection=day+180;confidence*=.5;leadParty=rng.i(5);govE=parties[leadParty].e;govS=parties[leadParty].s;}approval=.5;}
 if(day>=nextElection){if(pol.democracy>.08)election();else nextElection=day+360;}
 if(pol.elected_rule>.5)electedRule();
}

// ---- environment
void environmentMonth(){int m=(day/30)%12;(void)m;rainX=.86*rainX+.16*rng.n();rain=clamp(1+rainX*(1+.12*temp),.1,2.2);temp+=par.warming_per_year/12;double dr=rain<.75?(.75-rain)*.9:rain>1.45?(rain-1.45)*.45:0;double h=clamp((1-par.crop_loss_per_degree*temp)*(1-dr),.2,1.2);harvest+=.25*(h-harvest);if(rain<.5&&rng.u()<.15)say(6,"Drought is cutting harvests");
 // forests: logistic regrowth, logging near materials sites
 for(auto&f:F)if(f.alive&&f.sector==MATERIALS&&f.bld>=0){int c=cellAt(B[f.bld].x,B[f.bld].z);double take=.012*f.w.size()*(1-.8*pol.land_protection);for(int k=0;k<6&&take>0;k++){int x=c%G+rng.i(9)-4,y=c/G+rng.i(9)-4;if(x<0||y<0||x>=G||y>=G)continue;float&v=forest[y*G+x];double t=min((double)v*.5,take);v-=(float)t;take-=t;}}
 for(size_t c=0;c<forest.size();c++)if(forest0[c]>0)forest[c]+=(float)(.0022*forest[c]*(1-forest[c]/max(forest0[c],.05f))+.00008*forest0[c]);
 for(auto&t:T){double ind=0;for(auto&f:F)if(f.alive&&&T[f.town]==&t&&(f.sector==GOODS||f.sector==MATERIALS||f.sector==ENERGY))ind+=f.w.size();double tg=(ind/max(1,t.pop)*4.5*(1-.6*pol.emission_standard)+.55*emisPC*(1-.35*pol.emission_standard))+.10*std::log10(max(10,t.pop));t.poll+=.1*(tg-t.poll);}
 double k=1+.5*temp;if(rng.u()<.0045*k)trigger("flood",.6+rng.u()*.5);if(rng.u()<.005*k)trigger("storm",.5+rng.u()*.6);if(rain<.6&&rng.u()<.02*k)trigger("wildfire",.5+rng.u());
}
double emisPC=1;
void damage(int t,double share,bool homes){int n=0;for(auto&f:F)if(f.alive&&!f.pub&&f.town==t&&rng.u()<share*1.4){f.K*=1-.35*rng.u();n++;}if(homes)for(int i=0;i<(int)D.size();i++)if(D[i].town==t&&D[i].hh>=0&&rng.u()<share*.12){int h=D[i].hh;log(H[h].mem[0],E_EVICTED);settle(h,-1);D[i].quality=max(.4f,D[i].quality*.8f);}}
bool trigger(const string&e,double m,int town=-1){if(!std::isfinite(m))return false;int t=town>=0&&town<(int)T.size()?town:rng.i((int)T.size());char b[200];
 if(e=="pandemic"){for(int i:infected)P[i].inf=0;infected.clear();path.name="Novel virus";path.r0=2.9*std::sqrt(clamp(m,.1,6));path.ifr=.006*clamp(m,.1,20);path.pandemic=true;path.start=day;path.vax=0;for(auto&p:P)p.immuneUntil=-1;for(int k=0;k<max(4,popNow/800);k++)infect(rng.i((int)P.size()));say(4,"A new virus is spreading");}
 else if(e=="drought"){rainX=-.75*clamp(m,0,1.3);harvest*=.8;say(6,"Severe drought");}
 else if(e=="flood"){damage(t,.35*m,true);say(6,"Flooding in "+T[t].name,t);}
 else if(e=="storm"){damage(t,.18*m,true);say(6,"A storm hits "+T[t].name,t);}
 else if(e=="earthquake"){damage(t,.8*m,true);for(int i=0;i<(int)P.size();i++)if(P[i].alive&&P[i].town==t&&rng.u()<.004*m)kill(i);say(6,"Earthquake in "+T[t].name,t);}
 else if(e=="wildfire"){for(int k=0;k<8*m;k++){int c=rng.i(G*G);if(forest[c]>.4)for(int a=-2;a<=2;a++)for(int q=-2;q<=2;q++){int id=c+q*G+a;if(id>=0&&id<G*G)forest[id]*=.15f;}}say(6,"Wildfire burns through the forests");}
 else if(e=="financial_crisis"){double l=.03*m*privDebt;double tot=0;for(auto&f:F)if(f.alive)tot+=f.loan;double x=min(l,tot*.5);for(auto&f:F)if(f.alive&&tot>0)f.loan-=x*f.loan/tot;bankE-=x;confidence*=clamp(1-.55*m,.05,1);for(auto&q:T)q.hpi*=clamp(1-.18*m,.3,1);for(auto&f:F)f.expD*=clamp(1-.06*m,.4,1);say(2,"Financial crisis: credit losses and collapsing confidence");}
 else if(e=="energy_shock"){energyShock*=1+1.5*m;say(2,"World energy prices surge");}
 else if(e=="trade_blockade"){tradeShock=clamp(1-.85*m,0,1);say(2,"Trade routes are blocked");}
 else if(e=="refugee_wave"){int n=(int)(popNow*.02*m/1.9);for(int k=0;k<n;k++)immigrate(rng.i((int)T.size()));snprintf(b,200,"About %d refugees arrive",(int)(n*1.9));say(4,b);}
 else if(e=="ai_breakthrough"){aiShock+=m;for(auto&f:F)if(f.alive&&!f.pub&&(f.sector==KNOWLEDGE||f.sector==SERVICES||f.sector==GOODS)&&rng.u()<.4*m)f.A*=1+.25*rng.u();say(3,"A breakthrough in automation spreads through firms");}
 else if(e=="resource_discovery"){fossil+=fossil0ref*.4*m;oreRes+=ore0ref*.4*m;say(6,"New resource deposits are found");}
 else if(e=="scandal"){corruption=min(.95,corruption+.05*m);approval*=clamp(1-.35*m,.05,1);for(auto&p:P)p.trust*=(float)clamp(1-.06*m,.3,1);say(5,"A corruption scandal shakes the government");}
 else if(e=="money_drop"){for(auto&h:H)if(h.alive){double x=m*avgWage*h.eq*.5;h.cash+=x;govB+=x;fl.spend+=x;}say(2,"The state sends money to every household");}
 else if(e=="early_election"){nextElection=day;say(5,"Early elections are called");}
 else if(e=="cash_trial"){trialAmt=m;trialEnd=day+1080;int n=0;vector<int> e2;for(int i=0;i<(int)P.size();i++){P[i].trial=false;if(P[i].alive&&age(P[i])>=21&&age(P[i])<41&&P[i].incomeZ<.45)e2.push_back(i);}trialPool=e2;for(int i:e2)if(Uc(i,130)<1/3.0){P[i].trial=true;n++;}snprintf(b,200,"Randomised cash trial starts with %d participants",n);say(1,b);}
 else return false;return true;}
vector<int> trialPool;

// ---- people directed from outside (an AI or a player living as this person)
string act(int id,const string&a,const string&arg){if(id<0||id>=(int)P.size()||!P[id].alive)return "no such living person";Person&p=P[id];double x=atof(arg.c_str());if(p.prisonM>0&&a!="opinion_economic"&&a!="opinion_social"&&a!="vote")return "this person is in prison";p.ctrl=true;double ag=age(p);
 auto sec=[&]{for(int s=0;s<NP;s++)if(arg==SECN[s])return s;for(int s=0;s<NSEC;s++){string n=SECN[s];for(char&c:n)c=(char)tolower(c);string q=arg;for(char&c:q)c=(char)tolower(c);if(n==q)return s;}return -1;};
 if(a=="quit"){if(p.employer<0)return "has no job";leaveJob(id);p.status=UNEMPLOYED;p.benefitLeft=0;log(id,E_QUIT);return "ok";}
 if(a=="seek_job"){if(ag<16)return "too young";int s=arg.empty()?-1:sec();vector<int> c;for(int i=0;i<(int)F.size();i++)if(F[i].alive&&F[i].vac>0&&F[i].town==p.town&&(s<0||F[i].sector==s)&&(p.employer<0||F[i].wageLvl*fitTo(p,F[i].sector)>F[p.employer].wageLvl*fitTo(p,F[p.employer].sector)))c.push_back(i);if(c.empty())return "no suitable vacancy in town";int b=c[0];for(int i:c)if(F[i].wageLvl*fitTo(p,F[i].sector)>F[b].wageLvl*fitTo(p,F[b].sector))b=i;double pr=.55*fitTo(p,F[b].sector)*(p.convictions?.6:1);if(rng.u()>pr)return "applied, but was turned down";p.enrolled=false;hire(id,b);F[b].vac--;log(id,E_HIRED,b);return "hired";}
 if(a=="move"){int t=-1;for(size_t i=0;i<T.size();i++)if(T[i].name==arg)t=(int)i;if(t<0&&!arg.empty()&&isdigit((unsigned char)arg[0]))t=atoi(arg.c_str());if(t<0||t>=(int)T.size())return "no such town";if(p.employer>=0&&F[p.employer].town!=t){leaveJob(id);p.status=UNEMPLOYED;}movePerson(id,t);return "ok";}
 if(a=="found_firm"){int s=sec();if(s<0||s>=NP)return "unknown sector";if(ag<18)return "too young";if(H[p.hh].cash<avgWage)return "not enough savings";foundFirm(id,s);return "ok";}
 if(a=="save"){H[p.hh].saveBias=clamp(x,-2,2);return "ok";}
 if(a=="study"){if(p.enrolled)return "already studying";leaveJob(id);p.enrolled=true;p.status=STUDENT;p.consc=-4.5f;return "ok";}
 if(a=="befriend"){int q=atoi(arg.c_str());if(q<0||q>=(int)P.size()||!P[q].alive||q==id)return "no such person";befriend(id,q);return "ok";}
 if(a=="opinion_economic"){p.ideoE=(float)clamp(x,-1,1);return "ok";}if(a=="opinion_social"){p.ideoS=(float)clamp(x,-1,1);return "ok";}
 if(a=="vote"){int k=atoi(arg.c_str());for(int i=0;i<5;i++)if(arg==parties[i].name)k=i;if(k<0||k>4)return "no such party";p.party=(uint8_t)k;p.ideoE=(float)parties[k].e;p.ideoS=(float)parties[k].s;return "ok";}
 if(a=="protest"){p.protest=true;p.griev=.6f;for(int f:p.friends)if(f>=0)P[f].griev=min(1.f,P[f].griev+.05f);log(id,E_PROTEST);return "ok";}
 if(a=="donate"){double v=min(x*avgWage,max(0.0,H[p.hh].cash));int b=-1;for(int k=0;k<200;k++){int c=rng.i((int)P.size());if(P[c].alive&&P[c].incomeZ<-.8&&P[c].hh!=p.hh){b=c;break;}}if(b<0)return "nobody to help";H[p.hh].cash-=v;H[P[b].hh].cash+=v;p.happy=min(10.f,p.happy+.15f);P[b].trust=min(1.f,P[b].trust+.05f);return "ok";}
 if(a=="separate"){if(p.partner<0)return "has no partner";divorce(id);return "ok";}
 if(a=="have_child"){int m=p.sex?id:p.partner;if(m<0||age(P[m])<18||age(P[m])>46)return "not possible";if(day-P[m].lastChild<300)return "not yet";giveBirth(m);return "ok";}
 if(a=="commit_theft"){if(ag<16)return "not possible";commit(id);return P[id].prisonM>0?"caught and sentenced":"got away with it";}
 return "unknown action";}
