// Geography, towns, streets, buildings. Included inside struct Sim.
static double vnoise(int x,int y,uint64_t s){return (mix(s^((uint64_t)(uint32_t)x*73856093ull)^((uint64_t)(uint32_t)y*19349663ull<<16))>>11)*(1.0/9007199254740992.0);}
static double noise(double x,double y,uint64_t s){int xi=(int)std::floor(x),yi=(int)std::floor(y);double fx=x-xi,fy=y-yi;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);
 double a=vnoise(xi,yi,s),b=vnoise(xi+1,yi,s),c=vnoise(xi,yi+1,s),d=vnoise(xi+1,yi+1,s);return a+(b-a)*fx+(c-a)*fy+(a-b-c+d)*fx*fy;}
static double fbm(double x,double y,uint64_t s,int o){double v=0,a=.5,n=0;for(int i=0;i<o;i++){v+=a*noise(x,y,s+i*131);n+=a;x*=2.03;y*=2.03;a*=.5;}return v/n;}
int cellAt(float x,float z)const{int i=(int)((x+HALF)/CELL),j=(int)((z+HALF)/CELL);i=i<0?0:(i>=G?G-1:i);j=j<0?0:(j>=G?G-1:j);return j*G+i;}
float heightAt(float x,float z)const{float fx=(x+HALF)/CELL-.5f,fz=(z+HALF)/CELL-.5f;fx=(float)clamp(fx,0,G-1.001);fz=(float)clamp(fz,0,G-1.001);int i=(int)fx,j=(int)fz;fx-=i;fz-=j;
 float a=hgt[j*G+i],b=hgt[j*G+i+1],c=hgt[(j+1)*G+i],d=hgt[(j+1)*G+i+1];return a+(b-a)*fx+(c-a)*fz+(a-b-c+d)*fx*fz;}

void applyProfile(){
 auto&p=pol;
 if(profile=="nordic"){initIneq=.8;p.income_tax_low=.20;p.income_tax_mid=.34;p.income_tax_top=.50;p.vat=.20;p.unemployment_benefit=.72;p.benefit_months=24;p.child_benefit=.07;p.childcare=.9;p.social_floor=.27;p.health_spending=.09;p.health_copay=.04;p.education_spending=.065;p.tuition=0;p.union_power=.65;p.anti_corruption=.9;p.sentence_severity=.6;p.rehabilitation=.8;p.labor_protection=.3;p.renewable_subsidy=.2;p.carbon_tax=.3;p.trade_openness=1.3;}
 else if(profile=="liberal_market"){initIneq=1.35;p.income_tax_low=.11;p.income_tax_mid=.21;p.income_tax_top=.33;p.vat=.07;p.corporate_tax=.21;p.unemployment_benefit=.42;p.benefit_months=6;p.child_benefit=.02;p.childcare=.2;p.social_floor=.11;p.health_spending=.065;p.health_copay=.35;p.tuition=.35;p.min_wage=.30;p.union_power=.1;p.labor_protection=.1;p.sentence_severity=2.5;p.rehabilitation=.15;p.police_spending=.013;p.trade_openness=.7;p.immigration=.004;p.antitrust=.35;p.housing_support=.08;p.public_housing=.03;p.media_polarization=.6;}
 else if(profile=="developing"){devLevel=.28;initIneq=1.5;p.income_tax_low=.05;p.income_tax_mid=.13;p.income_tax_top=.25;p.tax_allowance=.5;p.vat=.13;p.unemployment_benefit=.1;p.benefit_months=2;p.pension_rate=.18;p.child_benefit=0;p.social_floor=.05;p.health_spending=.028;p.health_copay=.5;p.education_spending=.036;p.compulsory_age=13;p.childcare=.05;p.police_spending=.008;p.anti_corruption=.25;p.property_rights=.55;p.infrastructure=.035;p.emission_standard=.05;p.housing_support=0;p.administration=.03;p.debt_target=.5;p.min_wage=.35;p.tariff=.08;par.tfp_growth=.022;par.fertility_scale=.92;par.natural_unemployment=.07;}
 else if(profile=="petrostate"){resourceRich=6;initIneq=1.3;p.income_tax_low=0;p.income_tax_mid=.02;p.income_tax_top=.05;p.vat=.05;p.resource_royalty=.78;p.pension_rate=.35;p.social_floor=.12;p.health_spending=.045;p.education_spending=.045;p.corporate_tax=.1;p.democracy=.15;p.press_freedom=.2;p.repression=.6;p.anti_corruption=.3;p.trade_openness=1.4;p.immigration=.015;p.debt_target=.2;p.carbon_tax=0;p.emission_standard=.1;}
 else if(profile=="autocracy"){initIneq=1.15;p.democracy=.05;p.press_freedom=.1;p.repression=.7;p.anti_corruption=.25;p.property_rights=.6;p.media_polarization=.1;p.administration=.06;p.police_spending=.02;p.trade_openness=.8;}
 else if(profile=="green_commons"){initIneq=.7;p.wealth_tax=.02;p.inheritance_tax=.45;p.carbon_tax=1.2;p.renewable_subsidy=.6;p.land_protection=.8;p.emission_standard=.8;p.ubi=.12;p.public_housing=.6;p.social_floor=.24;p.income_tax_low=.24;p.income_tax_mid=.38;p.income_tax_top=.6;p.vat=.2;p.trade_openness=.7;}
}

void genWorld(){
 hgt.assign(G*G,0);fert=forest=ore=pollu=hgt;river.assign(G*G,0);
 uint64_t s=mix(seed^0xABCDEF);double ang=vnoise(3,7,s)*6.283,ca=std::cos(ang),sa=std::sin(ang);
 for(int j=0;j<G;j++)for(int i=0;i<G;i++){double x=(i-G/2.0)/(G/2.0),y=(j-G/2.0)/(G/2.0);double r=std::sqrt(x*x+y*y)+.18*(fbm(x*2.2+9,y*2.2+4,s+5,3)-.5);
  double land=clamp((.93-r)/.28,0,1);land=land*land*(3-2*land);double ridge=1-std::fabs(2*fbm(x*1.7+3,y*1.7+8,s+17,5)-1);double side=clamp((x*ca+y*sa)*1.1+.18,0,1);
  double h=-26+land*(33+26*(fbm(x*2.6+1,y*2.6+2,s+31,4)-.45)+side*side*430*std::pow(ridge,3.2));hgt[j*G+i]=(float)h;}
 // rivers: steepest descent with pit carving
 for(int k=0;k<3;k++){int best=-1;double bv=0;for(int t=0;t<400;t++){int i=8+rng.i(G-16),j=8+rng.i(G-16);double h=hgt[j*G+i]*(.6+.4*rng.u());if(h>bv&&!river[j*G+i]){bv=h;best=j*G+i;}}
  if(best<0)break;int c=best;double h=hgt[c];for(int st=0;st<400;st++){river[c]=1;hgt[c]=(float)min((double)hgt[c],h);if(h<=0)break;int ci=c%G,cj=c/G;int nb=-1;double nh=1e9;
   for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)if(a||b){int i=ci+a,j=cj+b;if(i<1||j<1||i>=G-1||j>=G-1)continue;int q=j*G+i;if(river[q]&&hgt[q]>=h-.001)continue;double v=hgt[q]+.6*std::sqrt(sq(i-G/2.0)+sq(j-G/2.0))*-.12+(a&&b?.4:0);if(v<nh){nh=v;nb=q;}}
   if(nb<0)break;h=min(h-.05,(double)hgt[nb]);c=nb;}}
 for(int j=0;j<G;j++)for(int i=0;i<G;i++){int c=j*G+i;double h=hgt[c];double wet=fbm(i*.05+5,j*.05+3,s+77,3);bool nearR=false;for(int a=-3;a<=3;a++)for(int b=-3;b<=3;b++){int x=i+a,y=j+b;if(x>=0&&y>=0&&x<G&&y<G&&river[y*G+x])nearR=true;}
  fert[c]=h>1.5&&h<70?(float)clamp(.35+.8*wet+(nearR?.25:0)-h/160,0,1.2):0;
  forest[c]=h>3&&h<190?(float)clamp((fbm(i*.07+20,j*.07+11,s+99,4)-.40)*4.2+(h>45?.35:0),0,1):0;
  ore[c]=h>25?(float)clamp((fbm(i*.09+40,j*.09+31,s+123,3)-.5)*4,0,1):0;}
 // towns
 static const char*TN[]={"Aldermoor","Brinehaven","Castlebeck","Dunmere","Eastwold","Fernhollow","Greyford","Highmarsh","Ivybridge","Kestrel Bay"};
 double shares=0;for(int k=0;k<nTowns;k++)shares+=1.0/(k+1);
 for(int k=0;k<nTowns;k++){double share=1.0/(k+1)/shares;double rad=clamp(std::sqrt(N0*share/2.3*760/3.1416)*1.05,120,1100);double bv=-1e9;float bx=0,bz=0;
  for(int t=0;t<3000;t++){double x=(rng.u()*2-1)*HALF*.72,z=(rng.u()*2-1)*HALF*.72;int c=cellAt(x,z);if(hgt[c]<2||hgt[c]>60)continue;double score=fert[c]*1.0;
   double lo=1e9,hi=-1e9;int wet=0;for(int a=0;a<16;a++){double r2=rad*(a%2?1:.6);float hh=heightAt(x+std::cos(a*.3927)*r2,z+std::sin(a*.3927)*r2);lo=min(lo,(double)hh);hi=max(hi,(double)hh);wet+=hh<.8;}
   score-=(hi-lo)*.035+wet*.45;double coast=0;for(int a=0;a<8;a++)if(heightAt(x+std::cos(a*.785)*rad*1.7,z+std::sin(a*.785)*rad*1.7)<0)coast=1;score+=coast*(k==0?1.2:.3);
   bool ok=true;for(auto&o:T){double d=std::hypot(o.x-x,o.z-z);if(d<o.r+rad+420)ok=false;}if(!ok)continue;if(score>bv){bv=score;bx=x;bz=z;}}
  if(bv<-1e8){bx=(float)((rng.u()*2-1)*HALF*.5);bz=(float)((rng.u()*2-1)*HALF*.5);}
  Town t;t.name=TN[k%10];t.x=bx;t.z=bz;t.r=(float)rad;double sum=0;int n=0;for(int j=0;j<G;j++)for(int i=0;i<G;i++){double x=(i+.5)*CELL-HALF,z=(j+.5)*CELL-HALF;if(std::hypot(x-bx,z-bz)<rad){sum+=max(3.f,hgt[j*G+i]);n++;}}
  t.y=(float)clamp(n?sum/n:4,3,60);
  for(int j=0;j<G;j++)for(int i=0;i<G;i++){double x=(i+.5)*CELL-HALF,z=(j+.5)*CELL-HALF;double d=std::hypot(x-bx,z-bz);double w=clamp((rad+190-d)/150,0,1);w=w*w*(3-2*w);int c=j*G+i;if(w>0){hgt[c]=(float)(hgt[c]*(1-w)+t.y*w);if(w>.5){forest[c]*=(float)(1-w);river[c]=0;}}}
  T.push_back(t);}
 forest0=forest;
 // street grid lots: streets run along x every 56 m, avenues along z every 122 m
 for(size_t k=0;k<T.size();k++){Town&t=T[k];int nz=(int)(t.r/56)+2,nx=(int)(t.r/122)+2;
  for(int b=-nz;b<=nz;b++)for(int a=-nx;a<nx;a++)for(int l=0;l<5;l++)for(int sd=0;sd<2;sd++){float x=t.x+a*122+6+11+l*22,z=t.z+b*56+(sd?17:-17);double d=std::hypot(x-t.x,z-t.z);if(d>t.r+70||d<52)continue;if(heightAt(x,z)<.8)continue;
   t.lots.push_back({x,z,sd?3.14159f:0.f,(float)d,false});}
  Building pl;pl.type=B_PLAZA;pl.town=(int)k;pl.x=t.x;pl.z=t.z;pl.w=pl.d=70;t.plazaB=(int)B.size();B.push_back(pl);}
 for(auto&t:T)for(int k=0;k<max(1,(int)(t.lots.size()/90));k++)addBuilding((int)(&t-&T[0]),B_PARK,t.r*(.25+.6*rng.u()),1);
 buildRoads();
}
int addBuilding(int town,int type,double pref,int cap){Town&t=T[town];int best=-1;double bd=1e9;for(size_t i=0;i<t.lots.size();i++)if(!t.lots[i].used){double d=std::fabs(t.lots[i].dist-pref)+8*vnoise((int)i,type,seed);if(d<bd){bd=d;best=(int)i;}}
 Building b;b.type=type;b.town=town;b.cap=cap;if(best>=0){Lot&l=t.lots[best];l.used=true;b.x=l.x;b.z=l.z;b.rot=l.rot;b.lot=best;}else{for(int tr=0;tr<60;tr++){double a=rng.u()*6.283,r=t.r+60+rng.u()*220;b.x=(float)(t.x+std::cos(a)*r);b.z=(float)(t.z+std::sin(a)*r);if(heightAt(b.x,b.z)>1)break;}b.rot=(float)(rng.u()*6.28);}
 B.push_back(b);return (int)B.size()-1;}
int siteBuilding(int town,int sector){ // farms, mines and power plants sit where the resource is
 for(size_t i=0;i<B.size();i++)if(B[i].vacant&&B[i].type==B_FIRM0+sector&&B[i].town==town){B[i].vacant=false;return (int)i;}
 Town&t=T[town];double bv=-1e9;float bx=t.x,bz=t.z;for(int k=0;k<260;k++){double a=rng.u()*6.283,r=t.r+90+rng.u()*(sector==FOOD?700:950);float x=(float)(t.x+std::cos(a)*r),z=(float)(t.z+std::sin(a)*r);if(std::fabs(x)>HALF*.93||std::fabs(z)>HALF*.93)continue;float h=heightAt(x,z);if(h<1.5)continue;int c=cellAt(x,z);
  double sl=std::fabs(heightAt(x+40,z)-heightAt(x-40,z))+std::fabs(heightAt(x,z+40)-heightAt(x,z-40));double v=(sector==FOOD?2*fert[c]-forest[c]*.5:sector==MATERIALS?1.5*ore[c]+.6*forest[c]:.4)-sl*.05-r/2500;for(auto&o:T)if(std::hypot(o.x-x,o.z-z)<o.r+70)v-=9;for(auto&b:B)if(b.type==B_FIRM0+FOOD||b.type==B_FIRM0+MATERIALS||b.type==B_FIRM0+ENERGY){double d=std::hypot(b.x-x,b.z-z);if(d<150)v-=4;}if(v>bv){bv=v;bx=x;bz=z;}}
 Building b;b.type=B_FIRM0+sector;b.town=town;b.x=bx;b.z=bz;b.rot=(float)(rng.i(4)*1.5708);B.push_back(b);int c=cellAt(bx,bz);if(sector==FOOD)for(int a=-1;a<=1;a++)for(int q=-1;q<=1;q++){int id=c+q*G+a;if(id>=0&&id<G*G)forest[id]*=.15f;}return (int)B.size()-1;}
void buildRoads(){ // A* between towns: connect each town to its nearest earlier town, plus one loop
 auto link=[&](int a,int b){vector<float> g(G*G,1e18f);vector<int> from(G*G,-1);std::vector<std::pair<float,int>> hp;int s=cellAt(T[a].x,T[a].z),e=cellAt(T[b].x,T[b].z);g[s]=0;hp.push_back({0,s});auto cmp=[](const std::pair<float,int>&x,const std::pair<float,int>&y){return x.first>y.first;};
  while(!hp.empty()){std::pop_heap(hp.begin(),hp.end(),cmp);auto t=hp.back();hp.pop_back();int c=t.second;if(c==e)break;int ci=c%G,cj=c/G;if(t.first>g[c]+std::hypot(ci-e%G,cj-e/G)+1e-3)continue;
   for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)if(x||y){int i=ci+x,j=cj+y;if(i<0||j<0||i>=G||j>=G)continue;int q=j*G+i;double st=std::hypot(x,y)*(1+std::fabs(hgt[q]-hgt[c])*.22+(hgt[q]<.6?9:0)+(river[q]?3:0));for(auto&r:roads)for(auto&w:r)if(std::fabs(w.first-((i+.5)*CELL-HALF))<20&&std::fabs(w.second-((j+.5)*CELL-HALF))<20){st*=.45;goto done;}done:
    if(g[c]+st<g[q]){g[q]=(float)(g[c]+st);from[q]=c;hp.push_back({g[q]+(float)std::hypot(i-e%G,j-e/G)*.45f,q});std::push_heap(hp.begin(),hp.end(),cmp);}}}
  vector<std::pair<float,float>> r;for(int c=e;c>=0;c=from[c])r.push_back({(c%G+.5f)*CELL-HALF,(c/G+.5f)*CELL-HALF});if(r.size()>1){r.front()={T[b].x,T[b].z};r.back()={T[a].x,T[a].z};}
  for(int it=0;it<3;it++)for(size_t k=1;k+1<r.size();k++){r[k].first=(r[k-1].first+2*r[k].first+r[k+1].first)/4;r[k].second=(r[k-1].second+2*r[k].second+r[k+1].second)/4;}roads.push_back(r);};
 for(int k=1;k<(int)T.size();k++){int b=0;double bd=1e18;for(int m=0;m<k;m++){double d=std::hypot(T[m].x-T[k].x,T[m].z-T[k].z);if(d<bd){bd=d;b=m;}}link(k,b);}
}
