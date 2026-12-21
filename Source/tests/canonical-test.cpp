// SPDX-License-Identifier: MIT
#include "voice.inc"
#include <cassert>
#include <memory>
namespace ex=foundry::execution;
static auto fresh(){return std::make_unique<Engine>();}
static ex::Recipe dry(Engine& e){auto q=e.book().recipe(0);for(int f:{ex::XVar,ex::YVar,ex::VelocityVar,ex::AngleVar,ex::GripVar,ex::ReleaseVar})q.v[f]=0;q.v[ex::ReleaseOn]=0;return q;}
static std::vector<double> render(Engine& e,ex::Recipe q){e.voices[0].configure(48000);e.execute(0,q,0,.8,48000);std::vector<double> out;for(int i=0;i<6000;i++)out.push_back(e.voices[0].tick(48000,1));return out;}
int main(){
 // Removed gesture mode/forced double timing cannot select a hidden DSP branch.
 auto a=fresh(),b=fresh();auto q=dry(*a);auto other=q;other.v[ex::Technique]=2;other.v[ex::SecondDelay]=73;other.v[ex::SecondStrength]=100;
 assert(render(*a,q)==render(*b,other));
 // Old main grip and gesture controls do not override explicit profile pressure.
 a=fresh();b=fresh();b->setParameterValue(8,100);b->setParameterValue(gestureId(0),HandBloom);
 assert(render(*a,q)==render(*b,q));
 // A profile's anchor cannot be shifted by angle, grip or named technique.
 b=fresh();q.v[ex::Angle]=44;q.v[ex::Grip]=80;render(*b,q);
 assert(b->voices[0].point.x==q[ex::X]&&b->voices[0].point.y==q[ex::Y]);
 // Tangential speed is an independent physical input and affects excitation.
 a=fresh();b=fresh();q=dry(*a);other=q;other.v[ex::MotionSpeed]=150;
 assert(render(*a,q)!=render(*b,other));
 // Public storage offsets and names survive appended motion fields.
 ex::Data data;data.set(ex::first+1+3*34,65);data.set(ex::first+1+3*34+26,0x636241);
 auto book=ex::book(a->a,slots(a->a),data);assert(book.recipe(3)[ex::X]==64);char name[25];book.name({0,3},name);assert(std::string(name)=="Abc");
 ex::Draft d;d.load(book,58,0);d.profile=3;d.recipe.v[ex::MotionSpeed]=120;assert(d.save(book,[&](int id,float value){if(id>=ex::first)data.set(id,value);}));
 assert(book.recipe(3)[ex::MotionSpeed]==120);book.name({0,3},name);assert(std::string(name)=="Abc");
 // Every microphone receives the same player-timed source.
 auto onset=[](int timing){auto e=fresh();e->studio.options.setup(pm::model::bell,0,true);e->setParameterValue(slotsId,2);
  e->studio.options.set(pm::model::sympathy,0);e->studio.options.set(pm::model::hands,0);e->studio.options.set(pm::model::human,1);e->studio.options.set(pm::model::profiles,1);e->studio.options.set(pm::model::style,4);
  e->setParameterValue(170,timing);e->setParameterValue(163,0);e->setParameterValue(linkId,0);for(int id:variations)e->setParameterValue(id,0);e->activate();
  float data[28][1024]{},*out[28];for(int c=0;c<28;c++)out[c]=data[c];MidiEvent event{0,3,{144,60,112}};e->run(nullptr,out,1024,&event,1,48000,0,0,true,true);
  std::array<int,2> first{-1,-1};for(int lane=0;lane<2;lane++)for(int t=0;t<1024;t++)if(std::abs(data[lane*2][t])>1e-9){first[lane]=t;break;}return first;
 };
 auto onTime=onset(0),late=onset(100);assert(late[0]>onTime[0]&&late[1]>onTime[1]);assert(std::abs((late[0]-onTime[0])-(late[1]-onTime[1]))<=1);
 // Acoustic emission follows a moving rebound, independent of the stored anchor.
 a=fresh();a->studio.options.setup(pm::model::bell,0);a->studio.options.set(pm::model::human,0);a->studio.options.set(pm::model::profiles,0);a->setParameterValue(21,100);q=dry(*a);q.v[ex::X]=q.v[ex::Y]=64;q.v[ex::MotionSpeed]=100;q.v[ex::FollowThrough]=100;q.v[ex::MotionDirection]=0;
 a->executionPreviews.push({0,q});float l[128]{},r[128]{};float* out[]={l,r};for(int block=0;block<16;block++)a->run<MidiEvent>(nullptr,out,128,nullptr,0);
 auto& v=a->voices[0];assert(v.lastContact.x>64&&v.point.x==64);auto size=shellSize(v.p);auto expected=pm::acoustic::bell({(size.width+2*size.wall)/20,size.length/20,(size.depth+2*size.wall)/20},v.lastContact.face,v.lastContact.x/127.,v.lastContact.y/127.);
 assert(std::abs(a->studio.field.input[0].scene.contact.position.x-expected.contact.position.x)<1e-6);
}
