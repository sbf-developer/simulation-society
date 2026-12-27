// Simulation Society engine. One struct holds the whole world, so a world can be cloned to run counterfactuals.
// Time base: 1 tick = 1 day; 30-day months; 360-day years. Money is double-entry (see checkBalance()).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "registry.hpp"
namespace soc {
using std::vector; using std::string; using std::max; using std::min;
inline double clamp(double x,double a,double b){return x<a?a:(x>b?b:x);}
inline double sq(double x){return x*x;}
inline double logis(double x){return 1/(1+std::exp(-x));}

inline uint64_t mix(uint64_t z){z+=0x9e3779b97f4a7c15ull;z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;z=(z^(z>>27))*0x94d049bb133111ebull;return z^(z>>31);}
struct Rng{uint64_t s=1;uint64_t next(){s+=0x9e3779b97f4a7c15ull;return mix(s);}
 double u(){return (next()>>11)*(1.0/9007199254740992.0);} int i(int n){return n<=0?0:(int)(next()%(uint64_t)n);}
 double n(){double a=max(u(),1e-12),b=u();return std::sqrt(-2*std::log(a))*std::cos(6.283185307179586*b);} };

enum Sector{FOOD,ENERGY,MATERIALS,GOODS,CONSTRUCTION,SERVICES,KNOWLEDGE,NP,HEALTH=7,EDU,POLICE,ADMIN,NSEC};
static const char*SECN[NSEC]={"Agriculture","Energy","Materials","Manufacturing","Construction","Services","Knowledge","Health","Education","Police","Administration"};
enum Status{CHILD,STUDENT,EMPLOYED,UNEMPLOYED,INACTIVE,RETIRED,PRISON,NSTATUS};
static const char*STN[NSTATUS]={"child","student","employed","unemployed","not working","retired","in prison"};
enum BType{B_HOUSE,B_APART,B_FIRM0=2,B_PRISON=13,B_PORT=14,B_PARK=15,B_PLAZA=16};
enum Trait{OPEN,CONS,EXTR,AGRE,NEUR,COG,RISK,PATI,ALTR,NTR};
static const char*TRN[NTR]={"openness","conscientiousness","extraversion","agreeableness","neuroticism","cognitive skill","risk tolerance","patience","altruism"};
enum Ev{E_BORN,E_SCHOOL,E_GRAD,E_HIRED,E_FIRED,E_QUIT,E_MARRY,E_DIVORCE,E_CHILD,E_MOVED,E_FOUNDED,E_BANKRUPT,E_ARREST,E_RELEASED,E_VICTIM,E_ILL,E_RECOVER,E_INFECT,E_RETIRED,E_BEREAVED,E_BOUGHT,E_EVICTED,E_IMMIG,E_DIED,E_PROTEST,E_INHERIT,E_LEFTHOME,E_CRIME,NEV};
static const char*EVN[NEV]={"Born","Started school","Finished education","Hired","Laid off","Quit a job","Moved in with a partner","Separated","Had a child","Moved town","Founded a firm","Went bankrupt","Convicted","Released from prison","Victim of a crime","Developed a chronic illness","Recovered","Caught an infection","Retired","Lost a family member","Bought a home","Lost their home","Immigrated","Died","Joined a protest","Inherited","Left the parental home","Committed an offence"};

struct Policy{
#define X(n,g,d,lo,hi,u,ds) double n=d;
 POLICIES(X)
#undef X
};
struct Param{
#define X(n,d,lo,hi,k,s) double n=d;
 PARAMS(X)
#undef X
};
struct RegP{const char*name,*group;double def,lo,hi;const char*unit,*desc;};
struct RegB{const char*name;double def,lo,hi;const char*kind,*src;};
static const RegP POLREG[]={
#define X(n,g,d,lo,hi,u,ds) {#n,g,d,lo,hi,u,ds},
 POLICIES(X)
#undef X
};
static const RegB PARREG[]={
#define X(n,d,lo,hi,k,s) {#n,d,lo,hi,k,s},
 PARAMS(X)
#undef X
};
constexpr int NPOL=sizeof(POLREG)/sizeof(RegP),NPAR=sizeof(PARREG)/sizeof(RegB);

// X(name, group, unit, description)
#define METRICS(X) \
 X(population,"People","people","Living population")\
 X(births,"People","per 1000/yr","Birth rate, last 12 months")\
 X(deaths,"People","per 1000/yr","Death rate, last 12 months")\
 X(fertility,"People","children","Total fertility rate, last 3 years")\
 X(life_expectancy,"People","years","Period life expectancy at birth, last 10 years")\
 X(median_age,"People","years","Median age")\
 X(net_migration,"People","per 1000/yr","Net migration, last 12 months")\
 X(happiness,"Wellbeing","0-10","Mean adult life satisfaction")\
 X(trust,"Wellbeing","0-1","Mean generalised trust")\
 X(health,"Wellbeing","0-1","Mean health")\
 X(stress,"Wellbeing","0-1","Mean adult stress")\
 X(gdp,"Economy","start = 100","Real GDP, first month after burn-in = 100")\
 X(gdp_per_capita,"Economy","start = 100","Real GDP per person, first month after burn-in = 100")\
 X(growth,"Economy","per year","Real GDP growth, year on year")\
 X(inflation,"Economy","per year","Consumer price inflation, year on year")\
 X(price_level,"Economy","index","Consumer price index")\
 X(interest_rate,"Economy","per year","Central bank rate")\
 X(avg_wage,"Economy","money/month","Average gross wage")\
 X(real_wage,"Economy","index","Average wage over consumer prices")\
 X(consumption_share,"Economy","of GDP","Household consumption")\
 X(investment_share,"Economy","of GDP","Private investment")\
 X(government_share,"Economy","of GDP","Government consumption and investment")\
 X(exports_share,"Economy","of GDP","Exports")\
 X(imports_share,"Economy","of GDP","Imports")\
 X(productivity,"Economy","index","Average firm technology level")\
 X(firms,"Economy","count","Active private firms")\
 X(bankruptcies,"Economy","per year","Share of firms failing, last 12 months")\
 X(private_debt,"Economy","of GDP","Household and firm bank debt")\
 X(house_price,"Economy","x yearly wage","Average dwelling price over yearly average wage")\
 X(unemployment,"Work","rate","Unemployed over labour force")\
 X(employment,"Work","rate","Employed share of people aged 20-64")\
 X(participation,"Work","rate","Labour force share of people aged 20-64")\
 X(vacancy_rate,"Work","rate","Open vacancies over jobs")\
 X(wage_min_ratio,"Work","ratio","Share of workers paid at the minimum wage")\
 X(gini_income,"Inequality","0-1","Gini of equivalised disposable household income")\
 X(gini_market,"Inequality","0-1","Gini of equivalised market income")\
 X(gini_wealth,"Inequality","0-1","Gini of household net wealth")\
 X(top10_income,"Inequality","share","Income share of the top 10%")\
 X(top1_wealth,"Inequality","share","Wealth share of the top 1%")\
 X(poverty,"Inequality","rate","People below 50% of median disposable income")\
 X(food_insecurity,"Inequality","rate","People in households that cannot buy enough food")\
 X(homeless,"Inequality","rate","People without a home")\
 X(mobility_ige,"Inequality","elasticity","Slope of child on parent log earnings (higher = less mobility)")\
 X(home_ownership,"Inequality","rate","Households that own their home")\
 X(gov_revenue,"State","of GDP","Government revenue")\
 X(gov_spending,"State","of GDP","Government spending including interest")\
 X(deficit,"State","of GDP","Government deficit, last 12 months")\
 X(debt,"State","of GDP","Government debt")\
 X(tax_adjustment,"State","multiplier","Multiplier the fiscal rule currently applies to tax rates")\
 X(spending_adjustment,"State","multiplier","Multiplier the fiscal rule currently applies to public budgets")\
 X(corruption,"State","0-1","Corruption level")\
 X(health_access,"Services","0-1","Share of needed care delivered")\
 X(school_quality,"Services","index","Teaching resources per pupil against the reference")\
 X(education_years,"Services","years","Mean schooling of people aged 25-64")\
 X(tertiary,"Services","rate","People aged 25-40 with 15+ years of schooling")\
 X(crime,"Law","per 1000/yr","Offences, last 12 months")\
 X(violent_crime,"Law","per 1000/yr","Violent offences, last 12 months")\
 X(prison,"Law","per 100k","Prisoners")\
 X(clearance,"Law","rate","Offences leading to conviction, last 12 months")\
 X(approval,"Politics","0-1","Adults who approve of the government")\
 X(polarization,"Politics","sd","Spread of political opinion")\
 X(gov_economic,"Politics","-1..1","Economic position of the government (left to right)")\
 X(gov_social,"Politics","-1..1","Social position of the government (liberal to conservative)")\
 X(turnout,"Politics","rate","Turnout at the last election")\
 X(protesters,"Politics","rate","Adults protesting this month")\
 X(regime,"Politics","0-1","Effective level of democracy")\
 X(emissions,"Environment","index","Fossil emissions per person, base about 1")\
 X(renewables,"Environment","share","Renewable share of energy")\
 X(energy_price,"Environment","real index","Energy price over consumer prices")\
 X(food_price,"Environment","real index","Food price over consumer prices")\
 X(pollution,"Environment","index","Air pollution where people live")\
 X(forest,"Environment","of initial","Standing forest")\
 X(fossil_reserves,"Environment","of initial","Remaining fossil reserves")\
 X(ore_reserves,"Environment","of initial","Remaining ore reserves")\
 X(temperature,"Environment","deg C","Warming since the start")\
 X(harvest,"Environment","index","Growing conditions, 1 = normal")\
 X(infected,"Health","rate","Currently infected")\
 X(epidemic_deaths,"Health","per 1000/yr","Deaths from infection, last 12 months")
enum MetricId{
#define X(n,g,u,d) M_##n,
 METRICS(X)
#undef X
 NMET};
struct RegM{const char*name,*group,*unit,*desc;};
static const RegM METREG[]={
#define X(n,g,u,d) {#n,g,u,d},
 METRICS(X)
#undef X
};

struct Life{int day;short type;int other;};
struct Person{
 bool alive=true;uint8_t sex=0,status=CHILD,culture=0,inf=0,party=0;bool enrolled=false,chronic=false,disabled=false,trial=false,ctrl=false,protest=false,immigrant=false,voted=false;
 int born=0,died=-1;int mother=-1,father=-1,partner=-1,hh=-1,town=0,employer=-1;
 float g[NTR]={0},t[NTR]={0};
 float edu=0,skill=0,exper=0,wageNoise=0,wage=0,lastWage=0,careerWage=0,hours=1;
 int unempM=0,benefitLeft=0,prisonM=0,crimes=0,convictions=0,infDay=0,immuneUntil=-1,lastChild=-100000,parity=0;
 float health=1,stress=0.3f,happy=6.5f,trust=0.5f,ideoE=0,ideoS=0,griev=0,incomeZ=0,earnAvg=0,parentEarn=0;
 int friends[8]={-1,-1,-1,-1,-1,-1,-1,-1};float consc=1; // consc: directed saving bias
 vector<Life> life;
};
struct Household{
 bool alive=true;vector<int> mem;int town=0,dwelling=-1;double cash=0,mortgage=0,loan=0,shares=0;
 double income=0,market=0,perm=0,capInc=0,unearned=0,rentPaid=0,rentIn=0,divIn=0,market0=0,wealth=0,bud[NP]={0},spend=0;float eq=1;bool hungry=false;int arrears=0;double saveBias=0;
};
struct Dwelling{int bld=-1,town=0,hh=-1,owner=-1;float quality=1;}; // owner -1 = state
struct Firm{
 bool alive=true,pub=false;int sector=0,town=0,bld=-1,owner=-1,founded=0;vector<int> w;
 double cash=0,loan=0,K=0,A=1,price=1,wageLvl=1,markup=0.16,inv=0,q=0,qcap=0,qplan=0,expD=0,expL=0,Kwant=0,dem=0,sales=0,unitCost=1,wageBill=0,inCost=0,capBuy=0,Lwant=0,Leff=0,profit=0,profAvg=0,green=0,eInt=1,prem=0;
 double inp[NP]={0},bud[NP]={0},ibud[NP]={0};int vac=0,distress=0,strikeM=0;
};
struct Building{int type=0,town=0;float x=0,z=0,w=10,d=10,rot=0;int floors=1,cap=1,firm=-1,occ=0;bool vacant=false;int lot=-1;float act=0;};
struct Lot{float x,z,rot,dist;bool used;};
struct Town{string name;float x,z,y,r;vector<Lot> lots;vector<int> pupils,unemployed;int pop=0;double hpi=1,unemp=0.06,poll=0;int plazaB=-1;};
struct News{int day;int kind;string text;int town;};
struct Party{const char*name;double e,s;double share=0.2;double seats=0.2;};
struct Project{int owner;int town;double cost,paid;bool pub;double plan=0;};
struct Pathogen{string name="Seasonal flu";double r0=1.35,ifr=0.0006;bool pandemic=false;int start=0;double vax=0;};

// intermediate inputs per unit of output [sector][input]
static const double IO[NP][NP]={
 {0,.05,.03,.08,0,.05,.03},{0,0,.09,.05,.01,.03,.03},{0,.08,0,.06,.01,.05,.02},{.05,.05,.17,0,0,.06,.05},
 {0,.03,.18,.10,0,.05,.05},{.04,.03,0,.07,.01,0,.07},{0,.01,0,.03,.01,.10,0}};
static const double MARG[NP]={.07,.04,0,.27,0,.45,.17};
static const double EDREQ[NSEC]={9,12,9,10,10,10,15,14,15.5,12.5,13};

struct Sim{
 // ---- configuration
 int N0=5000;uint64_t seed=1;string profile="balanced";double devLevel=1,resourceRich=1,initIneq=1,minorityShare=0.12;int nTowns=4;
 Policy pol;Param par;vector<uint8_t> locked=vector<uint8_t>(NPOL,0);
 // ---- state
 int day=0,burnDays=0;Rng rng;
 vector<Person> P;vector<Household> H;vector<Dwelling> D;vector<Firm> F;vector<Building> B;vector<Town> T;vector<Project> proj;vector<News> news;
 vector<int> infected;Pathogen path;
 static constexpr int G=128;static constexpr float CELL=40;static constexpr float HALF=G*CELL/2;
 vector<float> hgt,fert,forest,forest0,ore,pollu;vector<uint8_t> river;vector<vector<std::pair<float,float>>> roads;
 double W0=3000;double P_s[NP],Pw=1,fx=1,cpi=1,cpi0=1,avgWage=3000,medWage=3000,wageIdx=1,tfp=1;
 double govB=0,bankE=0,NFA=0,rate=0.03,taxAdj=1,piE=0.02,infl=0.02,GDPm=1,GDPmReal=1,KG=0,KGref=1;double fossil=1,oreRes=1,fossil0=1,ore0=1,greenShare=0.2;
 double corruption=0.25,regime=1,approval=0.5,govE=0,govS=0,rain=1,rainX=0,harvest=1,temp=0,careCap=1,careAccess=0.95,schoolQ=1,policeQ=1,justiceQ=1,unemp=0.06,sepBoost=1,tradeShock=1,energyShock=1,aiShock=0;int nextElection=0,revoltM=0,crisisM=0;
 double confidence=0.5;
 Party parties[5]={{"Labour",-.55,-.1},{"Green",-.4,-.6},{"Liberal",.35,-.45},{"Conservative",.45,.35},{"National",.0,.7}};int leadParty=0;
 double fertAcc=0;
 // monthly flows
 struct Flow{double C=0,I=0,Gc=0,X=0,M=0,rent=0,rev=0,spend=0,taxInc=0,taxCons=0,taxCorp=0,taxOther=0,sWel=0,sPen=0,sHea=0,sEdu=0,sOth=0,sInt=0;int births=0,deaths=0,crimes=0,violent=0,convict=0,fails=0,infDeaths=0,mig=0;double emis=0,harvestF=0;}fl;
 vector<Flow> flows;
 vector<std::array<float,NMET>> hist;double gdpBase=1,gdppcBase=1,rwBase=1;
 double dthA[2][22]={{0}},expA[2][22]={{0}},brthA[7]={0},womA[7]={0};
 double turnout=0;int protesters=0;double trialT=0;int trialEnd=0;double trialAmt=0;
 double vacTot=0;int employedTot=0;
 bool ready=false;

 double U(int id,int salt)const{return (mix(mix(seed*7919+(uint64_t)id*2654435761ull)^mix(((uint64_t)day<<20)+(uint64_t)salt*0x9E3779B1ull))>>11)*(1.0/9007199254740992.0);}
 double Uc(int id,int salt)const{return (mix(mix(seed*104729+(uint64_t)id)^mix((uint64_t)salt*0x51ED270Bull))>>11)*(1.0/9007199254740992.0);}
 double Nn(int id,int salt)const{double a=max(U(id,salt),1e-12),b=U(id,salt+50000);return std::sqrt(-2*std::log(a))*std::cos(6.283185307179586*b);}
 double age(const Person&p)const{return (day-p.born)/360.0;}
 int month()const{return day/30;} double year()const{return (day-burnDays)/360.0;}
 void log(int id,int type,int other=-1){auto&l=P[id].life;l.push_back({day,(short)type,other});}
 void say(int kind,const string&s,int town=-1){news.push_back({day,kind,s,town});if(news.size()>4000)news.erase(news.begin(),news.begin()+1000);}

 // ---- registry access
 double*polPtr(const string&n){int i=0;double*b=reinterpret_cast<double*>(&pol);for(;i<NPOL;i++)if(n==POLREG[i].name)return b+i;return nullptr;}
 double*parPtr(const string&n){int i=0;double*b=reinterpret_cast<double*>(&par);for(;i<NPAR;i++)if(n==PARREG[i].name)return b+i;return nullptr;}
 bool set(const string&n,double v,bool lock=true){
  if(!std::isfinite(v))return false;
  for(int i=0;i<NPOL;i++)if(n==POLREG[i].name){double*b=reinterpret_cast<double*>(&pol);double nv=clamp(v,POLREG[i].lo,POLREG[i].hi);
   if(ready&&std::fabs(nv-b[i])>1e-9&&lock){char s[160];snprintf(s,160,"Policy change: %s from %.3g to %.3g",n.c_str(),b[i],nv);say(1,s);}
   b[i]=nv;if(lock)locked[i]=1;return true;}
  for(int i=0;i<NPAR;i++)if(n==PARREG[i].name){double*b=reinterpret_cast<double*>(&par);b[i]=clamp(v,PARREG[i].lo,PARREG[i].hi);return true;}
  return false;}

 // ---- money. Deposits live in Household::cash and Firm::cash; the bank balances loans, bonds and foreign assets.
 double checkBalance()const{double dep=fundPool,ln=0;for(auto&h:H){dep+=h.cash;ln+=h.mortgage+h.loan;}for(auto&f:F){dep+=f.cash;ln+=f.loan;}return dep+bankE-ln-govB-NFA;}
 void govPay(double&acc,double x){acc+=x;govB+=x;fl.spend+=x;}
 void tax(double&acc,double x){acc-=x;govB-=x;fl.rev+=x;}

#include "world.inl"
#include "economy.inl"
#include "people.inl"
#include "polity.inl"
#include "report.inl"

 // ---- main loop
 void step(int days){for(int k=0;k<days;k++){day++;epidemicDay();if(day%30==0)monthStep();}}
 int dayDeaths=0;
 void monthStep(){fl=Flow();fl.deaths=fl.infDeaths=dayDeaths;dayDeaths=0;environmentMonth();economyMonth();healthMonth();demographyMonth();if((day/30)%12==8)schoolYear();crimeMonth();socialMonth();politicsMonth();record();}
 void init(){rng.s=mix(seed);applyProfile();genWorld();populate();initEconomy();ready=false;}
 void burn(int years){for(int i=0;i<years*12;i++)step(30);burnDays=day;hist.clear();news.clear();
  auto t=flows;gdpBase=gdppcBase=rwBase=0;/* bases are set by the first recorded month */ready=true;nextElection=day+(int)(pol.election_years*360);fossil0=fossil;ore0=oreRes;forest0=forest;temp=0;measure();
  char s[120];snprintf(s,120,"%d people live in %d towns",popCount(),(int)T.size());say(0,s);}
 int popCount()const{int n=0;for(auto&p:P)n+=p.alive;return n;}
};
} // namespace soc
