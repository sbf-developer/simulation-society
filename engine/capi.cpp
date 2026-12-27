// Flat C interface used by the Python harness (shared library) and the browser (WebAssembly).
#include "sim.hpp"
#if defined(_WIN32)
#define API extern "C" __declspec(dllexport)
#else
#define API extern "C" __attribute__((visibility("default")))
#endif
using namespace soc;
struct World{Sim s;string out;};
static double num(const string&v){return atof(v.c_str());}
API void*soc_new(const char*cfg,int burn){World*w=new World();Sim&s=w->s;string c=cfg?cfg:"";vector<std::pair<string,string>> kv;size_t i=0;while(i<c.size()){size_t e=c.find(';',i);if(e==string::npos)e=c.size();string t=c.substr(i,e-i);size_t q=t.find('=');if(q!=string::npos)kv.push_back({t.substr(0,q),t.substr(q+1)});i=e+1;}
 vector<std::pair<string,double>> later;for(auto&x:kv){if(x.first=="population")s.N0=(int)clamp(num(x.second),300,200000);else if(x.first=="seed")s.seed=(uint64_t)max(0.0,num(x.second));else if(x.first=="towns")s.nTowns=(int)clamp(num(x.second),1,10);else if(x.first=="profile")s.profile=x.second;else if(x.first=="minority_share")s.minorityShare=clamp(num(x.second),0,1);else if(x.first=="development")s.devLevel=clamp(num(x.second),.05,3);else if(x.first=="resources")s.resourceRich=clamp(num(x.second),.05,50);else if(x.first=="inequality")s.initIneq=clamp(num(x.second),0,4);else later.push_back({x.first,num(x.second)});}
 for(auto&x:later)s.set(x.first,x.second);double dv=s.devLevel;(void)dv;s.init();for(auto&x:later)s.set(x.first,x.second);if(burn>0)s.burn(burn);else{s.ready=true;s.measure();}return w;}
API void*soc_clone(void*p){World*w=new World();w->s=((World*)p)->s;return w;}
API void soc_free(void*p){delete (World*)p;}
API void soc_step(void*p,int days){((World*)p)->s.step(days<0?0:days);}
API int soc_set(void*p,const char*n,double v){return ((World*)p)->s.set(n,v);}
API int soc_unlock(void*p,const char*n){Sim&s=((World*)p)->s;for(int i=0;i<NPOL;i++)if(!strcmp(POLREG[i].name,n)||!strcmp(n,"*")){s.locked[i]=0;if(strcmp(n,"*"))return 1;}return !strcmp(n,"*");}
API int soc_event(void*p,const char*e,double m,int town){return ((World*)p)->s.trigger(e,m,town);}
API const char*soc_act(void*p,int id,const char*a,const char*arg){World*w=(World*)p;w->out=w->s.act(id,a,arg?arg:"");return w->out.c_str();}
API void soc_reseed(void*p,double seed){Sim&s=((World*)p)->s;s.seed=(uint64_t)seed;s.rng.s=mix((uint64_t)seed+12345);}
API const char*soc_json(void*p,const char*what,const char*arg){World*w=(World*)p;Sim&s=w->s;string k=what,a=arg?arg:"";if(k=="state")w->out=s.jState();else if(k=="policies")w->out=s.jPolicies();else if(k=="params")w->out=s.jParams();else if(k=="metrics")w->out=s.jMetrics();else if(k=="history")w->out=s.jHistory(a);else if(k=="news")w->out=s.jNews(a.empty()?-1000000000:atoi(a.c_str()));else if(k=="person")w->out=s.jPerson(atoi(a.c_str()));else if(k=="firm")w->out=s.jFirm(atoi(a.c_str()));else if(k=="building")w->out=s.jBuilding(atoi(a.c_str()));else if(k=="distributions")w->out=s.jDist();else if(k=="find")w->out=s.jFind(a);else w->out="{\"error\":\"unknown view\"}";return w->out.c_str();}
API const float*soc_buffer(void*p,const char*what,int*n){const auto&b=((World*)p)->s.buffer(what);*n=(int)b.size();return b.data();}
API int soc_buflen(void*p,const char*what){return (int)((World*)p)->s.buffer(what).size();}
API const float*soc_bufptr(void*p){return ((World*)p)->s.buf.data();}
API void*soc_alloc(int n){return malloc(n);} API void soc_dealloc(void*p){free(p);}
