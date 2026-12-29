// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include <string>
#include <cctype>

namespace foundry::execution {
// Append after all released effect and modeling parameters. Never move their IDs.
constexpr int first=parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots))+pm::model::count;
enum Field {X,Y,XVar,YVar,AreaAngle,Shape,Face,Velocity,VelocityVar,VelocitySource,
    Angle,AngleVar,Technique,ContactPoint,GlideSpeed,SecondDelay,SecondStrength,
    Grip,GripVar,Release,ReleaseVar,ReleaseOn,ReleaseDelay,GripRemaining,ReleaseCurve,Action,MotionSpeed,MotionDirection,FollowThrough,GripX,GripY,GripArea,
    WithdrawOn,WithdrawDelay,WithdrawAcceleration,CloseOn,CloseDelay,CloseTime,CloseCurve,Fields};
struct Spec {const char* key;const char* label;const char* unit;int low,high,initial,variation;};
inline constexpr Spec specs[]={
 {"x","X position","",0,127,64,XVar},{"y","Y position","",0,127,9,YVar},
 {"xVar","X variation","%",0,100,8,-1},{"yVar","Y variation","%",0,100,2,-1},
 {"rotation","Area angle","deg",0,179,0,-1},{"shape","Variation shape","",0,1,0,-1},{"face","Surface","",0,2,0,-1},
 {"velocity","Velocity","",1,127,112,VelocityVar},{"velocityVar","Velocity variation","%",0,100,0,-1},{"velocitySource","Velocity source","",0,1,0,-1},
 {"angle","Mallet angle","deg",0,55,0,AngleVar},{"angleVar","Angle variation","%",0,100,0,-1},
 {"technique","Contact technique","",0,2,0,-1},{"contactPoint","Mallet contact point","",0,2,0,-1},{"glideSpeed","Glide speed","%",0,100,40,-1},
 {"secondDelay","Second contact delay","ms",1,80,18,-1},{"secondStrength","Second strength","%",0,100,45,-1},
 {"grip","Grip amount","%",0,100,0,GripVar},{"gripVar","Grip variation","%",0,100,0,-1},
 {"release","Grip release time","ms",0,800,50,ReleaseVar},{"releaseVar","Release variation","%",0,100,0,-1},
 {"releaseOn","Release","",0,1,1,-1},{"releaseDelay","Release delay","ms",0,500,0,-1},
 {"gripRemaining","Grip remaining","%",0,100,0,-1},{"releaseCurve","Release curve","",0,2,0,-1},{"action","Action","",0,1,0,-1},
 {"motionSpeed","Tangential speed","cm/s",0,300,0,-1},{"motionDirection","Travel direction","deg",0,359,0,-1},
 {"followThrough","Follow-through","m/s2",0,200,0,-1},
 {"gripX","Hand X","%",0,100,50,-1},{"gripY","Hand Y","%",0,100,50,-1},{"gripArea","Hand area","%",0,100,50,-1},
 {"withdrawOn","Withdraw mallet","",0,1,0,-1},{"withdrawDelay","Withdraw after","ms",0,120,30,-1},
 {"withdrawAcceleration","Withdrawal acceleration","m/s2",0,200,100,-1},
 {"closeOn","Close hand","",0,1,0,-1},{"closeDelay","Closing delay","ms",0,500,0,-1},
 {"closeTime","Closing time","ms",0,800,50,-1},{"closeCurve","Closing curve","",0,2,2,-1}};
static_assert(std::size(specs)==Fields);
// Released profile words and names never move. New quantities use appended
// storage so host automation, layouts and v344 kits preserve their identities.
inline const char* category(int f){return f<=Face?"position":(f>=Grip&&f<=ReleaseCurve)||(f>=GripX&&f<=GripArea)||f>=CloseOn?"grip":"strike";}
constexpr int storedFields=26,nameWords=8,profileWords=storedFields+nameWords,layoutWords=128+nameWords;
constexpr int layoutStart=1+16*profileWords,legacySize=layoutStart+8*layoutWords;
constexpr int addedFields=6,profileSize=legacySize+16*addedFields,newStart=profileSize+maxSlots,newFields=Fields-WithdrawOn,size=newStart+16*newFields,end=first+size;
inline int profileId(int p,int f=0){return f<storedFields?first+1+p*profileWords+f:f<WithdrawOn?first+legacySize+p*addedFields+f-storedFields:first+newStart+p*newFields+f-WithdrawOn;}
inline int trimMigrationId(int bell){return first+profileSize+bell;}
inline int nameId(int p){return first+1+p*profileWords+storedFields;}
inline int layoutId(int l,int f=0){return first+layoutStart+(l-5)*layoutWords+f;}
inline float clean(int id,float v){
 if(!std::isfinite(v))return 0;
 int j=id-first,hi=0;
 if(j>=profileSize&&j<newStart)return std::clamp(v,0.f,55.f);
 if(j==0)hi=8;
 else if(j<layoutStart){int f=(j-1)%profileWords;hi=f<storedFields?specs[f].high+1:16777215;}
 else if(j<legacySize)hi=(j-layoutStart)%layoutWords<128?209:16777215;
 else if(j<profileSize)hi=specs[storedFields+(j-legacySize)%addedFields].high+1;
 else hi=specs[WithdrawOn+(j-newStart)%newFields].high+1;
 return std::clamp(std::round(v),0.f,float(hi));
}
inline int high(int id){return int(clean(id,16777215));}
struct Data {float v[size]{};void set(int id,float value){if(id>=first&&id<end)v[id-first]=clean(id,value);}};
inline double curve(double u,int kind){u=std::clamp(u,0.,1.);return kind==1?-std::expm1(-4*u)/-std::expm1(-4.):kind==2?u*u*(3-2*u):u;}
struct Recipe {
 int v[Fields]{};
 int operator[](int f)const{return v[f];}
 void set(int f,double x){if(f>=0&&f<Fields&&std::isfinite(x))v[f]=std::clamp(int(std::lround(x)),specs[f].low,specs[f].high);}
 void closeHand(){
  v[Grip]=100;v[GripVar]=0;v[ReleaseOn]=0;
  v[CloseOn]=1;v[CloseDelay]=0;v[CloseTime]=18;
 }
 double gripAt(double ms,double start=-1,double from=0)const{
  if(start<0)start=v[Grip];
  if(v[CloseOn]){
   if(ms<v[CloseDelay])return from;
   ms-=v[CloseDelay];
   if(v[CloseTime]&&ms<v[CloseTime])return from+(start-from)*curve(ms/v[CloseTime],v[CloseCurve]);
   ms-=v[CloseTime];
  }
  if(!v[ReleaseOn]||ms<v[ReleaseDelay])return start;
  const double u=v[Release]?curve((ms-v[ReleaseDelay])/v[Release],v[ReleaseCurve]):1;
  return start*(1+(v[GripRemaining]*.01-1)*u);
 }
 static bool retired(int f){return f==Technique||f==GlideSpeed||f==SecondDelay||f==SecondStrength;}
 static const char* choice(int f,int v){
  if(f==VelocitySource)return v?"Fixed":"From MIDI";
  if(f==ContactPoint)return v==2?"Shaft":v==1?"Shoulder":"Tip";
  if(f==ReleaseCurve)return v==2?"S-curve":v==1?"Fast opening":"Linear";
  if(f==CloseCurve)return v==2?"S-curve":v==1?"Fast closing":"Linear";
  return nullptr;
 }
 bool enabled(int f)const{return (!v[Action]||std::string(category(f))=="grip")&&(!((f>=Release&&f<=ReleaseCurve)&&f!=ReleaseOn)||v[ReleaseOn])&&(f!=Velocity||v[VelocitySource])&&(!(f>=WithdrawDelay&&f<=WithdrawAcceleration)||v[WithdrawOn])&&(!(f>=CloseDelay&&f<=CloseCurve)||v[CloseOn]);}
};
// The only active hand envelope. Incoming live grip takes over this contact
// smoothly until the next strike; stored profile settings remain untouched.
struct GripEnvelope {
 bool active=false;double initial=0,final=0,grip=0,elapsed=0,delay=0,duration=0;
 int curve=0;
 double from=0,closeDelay=0,closeDuration=0;int closeCurve=0;
 void start(const Recipe& q,double previous=0){
  active=true;elapsed=0;initial=q[Grip]*.01;final=q[ReleaseOn]?initial*q[GripRemaining]*.01:initial;
  from=std::clamp(previous,0.,1.);closeDelay=q[CloseOn]?q[CloseDelay]*.001:0;closeDuration=q[CloseOn]?q[CloseTime]*.001:0;closeCurve=q[CloseCurve];
  delay=q[ReleaseOn]?q[ReleaseDelay]*.001:0;duration=q[ReleaseOn]?q[Release]*.001:0;curve=q[ReleaseCurve];advance(0);
 }
 void takeover(double value){if(!active)return;initial=grip;final=std::clamp(value,0.,1.);delay=elapsed=closeDelay=closeDuration=0;duration=.005;curve=2;}
 void advance(double dt){elapsed+=dt;if(elapsed<closeDelay){grip=from;return;}double t=elapsed-closeDelay;
  if(t<closeDuration){grip=from+(initial-from)*execution::curve(t/closeDuration,closeCurve);return;}
  t-=closeDuration;if(t<delay){grip=initial;return;}double u=duration>0?execution::curve((t-delay)/duration,curve):1;grip=initial+(final-initial)*u;
 }
};
struct Book:pm::play::Book {
 const Data* extra=nullptr;
 int layout()const{return extra&&extra->v[0]?4+int(extra->v[0]):pm::play::Book::layout();}
 bool layoutUsed(int l)const{return l<5||extra->v[layoutId(l,128)-first]!=0;}
 int routeId(int l,int note)const{return l<5?base+keys+128*l+note:layoutId(l,note);}
 pm::play::Route routeAt(int l,int note)const{
  if(note<0||note>127)return {};
  if(l<5){ // Resolve the factory layout without mutating the live parameter bank.
   auto b=static_cast<const pm::play::Book&>(*this);
   std::array<float,pm::play::Book::profiles> prefix{};
   std::copy_n(data,prefix.size(),prefix.data());prefix[0]=float(l);b.data=prefix.data();return b.route(note);
  }
  int code=int(extra->v[layoutId(l,note)-first]);
  return code==1?pm::play::Route{-2}:code>=2&&(code-2)/16<slots?pm::play::Route{(code-2)/16,(code-2)%16}:pm::play::Route{};
 }
 pm::play::Route route(int note)const{
  if(layout()<5)return pm::play::Book::route(note);
  int code=note<0||note>127?0:int(extra->v[layoutId(layout(),note)-first]);
  return code==1?pm::play::Route{-2}:code>=2&&(code-2)/16<slots?pm::play::Route{(code-2)/16,(code-2)%16}:pm::play::Route{};
 }
 static void decode(const float* data,char* out){int n=0;for(int i=0;i<nameWords;i++){int w=int(data[i]);for(int j=0;j<3;j++,w>>=8)if((w&255)>=32&&(w&255)<127)out[n++]=char(w&255);}out[n]=0;}
 void layoutName(int l,char* out)const{if(l<5)std::snprintf(out,25,"%s",pm::play::layouts[l]);else decode(extra->v+layoutId(l,128)-first,out);}
 void name(pm::play::Route r,char* out)const{decode(extra->v+nameId(r.index)-first,out);if(!*out)pm::play::Book::name(r,out);}
 bool edited(int p)const{return extra&&extra->v[profileId(p)-first]!=0;}
 Recipe recipe(int index)const{
  Recipe r;for(int f=0;f<Fields;f++)r.v[f]=specs[f].initial;
  auto p=read({0,index});
  for(auto pair:{std::pair{X,pm::play::X},{Y,pm::play::Y},{AreaAngle,pm::play::Rotation},{Shape,pm::play::Shape},{Face,pm::play::Face},{Grip,pm::play::Pressure},{GripVar,pm::play::PressureSpread},{Release,pm::play::Release}})r.v[pair.first]=p[pair.second];
  r.v[XVar]=int(std::lround(p[pm::play::SpreadX]*100./127));r.v[YVar]=int(std::lround(p[pm::play::SpreadY]*100./127));r.v[Action]=p[pm::play::Gesture]==4;
  for(int f=0;f<Fields;f++){int raw=int(extra->v[profileId(index,f)-first]);if(raw)r.set(f,raw-1);}
  // Import older named techniques once into explicit motion. They no longer
  // select a sound-generation branch. New profiles store these values directly.
  if(!extra->v[profileId(index,MotionSpeed)-first]){
   r.v[MotionSpeed]=r[Technique]==1?r[GlideSpeed]*2:0;
  }
  if(!extra->v[profileId(index,FollowThrough)-first])r.v[FollowThrough]=r[Technique]==2?80:0;
  // Old chokes ignored their stored hand fields entirely. Preserve their
  // stopping intent until the new hand recipe has been explicitly saved.
  if(r[Action]&&!extra->v[profileId(index,CloseOn)-first]){
   r.closeHand();
  }
  return r;
 }
 bool used(int p)const{
  for(int f=0;f<Fields;f++)if(extra->v[profileId(p,f)-first])return true;
  for(int f=0;f<nameWords;f++)if(extra->v[nameId(p)-first+f])return true;
  for(int f=0;f<words;f++)if(data[start({0,p})+f])return true;
  for(int l=0;l<13;l++)if(layoutUsed(l))for(int n=0;n<128;n++){auto r=routeAt(l,n);if(r.assigned()&&r.index==p)return true;}
  return false;
 }
};
inline Book book(const float* a,int slots,const Data& extra){Book b;static_cast<pm::play::Book&>(b)=Executions::book(a,slots);b.extra=&extra;return b;}
struct Draft {
 int note=-1,part=0,profile=0,layout=0;Recipe recipe;bool createProfile=false,createLayout=false,dirty=false;
 std::string profileName,layoutName,error;int revision=0;
 void load(Book b,int n,int preferred){note=n;layout=b.layout();auto r=b.route(n);part=r.assigned()?r.part:std::clamp(preferred,0,b.slots-1);profile=r.assigned()?r.index:0;select(b,profile);createProfile=createLayout=dirty=false;error.clear();revision++;}
 void select(Book b,int p){profile=std::clamp(p,0,15);recipe=b.recipe(profile);char name[25];b.name({part,profile},name);profileName=name;b.layoutName(layout,name);layoutName=name;dirty=true;revision++;}
 void edit(int f,double v){recipe.set(f,v);dirty=true;error.clear();revision++;}
 template<class Fn>void affected(Book b,Fn fn)const{
  int destination=createLayout?13:layout;
  if(!createProfile)for(int l=0;l<13;l++)if(b.layoutUsed(l))for(int n=0;n<128;n++){
   auto r=b.routeAt(l,n);if(r.assigned()&&r.index==profile&&!(l==destination&&n==note))fn(l,n,r.part,false);
  }
  if(createLayout&&!createProfile)for(int n=0;n<128;n++)if(n!=note){auto r=b.routeAt(layout,n);if(r.assigned()&&r.index==profile)fn(13,n,r.part,false);}
  fn(destination,note,part,true);
 }
 static std::string lower(std::string s){for(char& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
 static bool valid(const std::string& s){return !s.empty()&&s.size()<=24&&s.front()!=' '&&s.back()!=' '&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32&&c<127;});}
 template<class Write>bool save(Book b,Write write){
  int p=profile,l=layout;error.clear();char name[25];
  if(createProfile){if(!valid(profileName)){error="Use 1–24 printable characters for the profile name.";return false;}
   for(int i=0;i<16;i++){b.name({part,i},name);if(lower(name)==lower(profileName)){error="That profile name already exists.";return false;}}
   p=-1;for(int i=8;i<16;i++)if(!b.used(i)){p=i;break;}if(p<0){error="All eight user profiles are in use.";return false;}}
  if(createLayout){if(!valid(layoutName)){error="Use 1–24 printable characters for the layout name.";return false;}
   for(int i=0;i<13;i++)if(b.layoutUsed(i)){b.layoutName(i,name);if(lower(name)==lower(layoutName)){error="That layout name already exists.";return false;}}
   l=-1;for(int i=5;i<13;i++)if(!b.layoutUsed(i)){l=i;break;}if(l<0){error="All eight user layouts are in use.";return false;}}
  auto putName=[&](int id,const std::string& s){for(int i=0;i<nameWords;i++){unsigned word=0;for(int j=0;j<3;j++)if(size_t(i*3+j)<s.size())word|=unsigned((unsigned char)s[i*3+j])<<(8*j);write(id+i,float(word));}};
  if(createLayout){for(int n=0;n<128;n++)write(layoutId(l,n),b.routeAt(layout,n).code());putName(layoutId(l,128),layoutName);}
  for(int f=0;f<Fields;f++)write(profileId(p,f),recipe[f]+1);
  if(createProfile)putName(nameId(p),profileName);
  // Mirror the legacy chart for shared piano overlays and older UI readers.
  const std::pair<int,pm::play::Field> pairs[]={{X,pm::play::X},{Y,pm::play::Y},{AreaAngle,pm::play::Rotation},{Shape,pm::play::Shape},{Face,pm::play::Face},{Grip,pm::play::Pressure},{GripVar,pm::play::PressureSpread},{Release,pm::play::Release}};
  for(auto pair:pairs)write(b.base+b.start({part,p})+pair.second,recipe[pair.first]+1);
  write(b.base+b.start({part,p})+pm::play::SpreadX,std::lround(recipe[XVar]*127./100)+1);
  write(b.base+b.start({part,p})+pm::play::SpreadY,std::lround(recipe[YVar]*127./100)+1);
  write(b.base+b.start({part,p})+pm::play::Gesture,recipe[Action]?5:1);
  write(b.routeId(l,note),pm::play::Route{part,p}.code());
  if(l<5)write(b.base,l);
  write(first,l<5?0:l-4);
  profile=p;layout=l;createProfile=createLayout=dirty=false;revision++;return true;
 }
};
}
