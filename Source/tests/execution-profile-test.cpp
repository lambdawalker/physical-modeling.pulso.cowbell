// SPDX-License-Identifier: MIT
#include "voice.inc"
#include <cassert>
#include <memory>
#include <iostream>
namespace ex=foundry::execution;
static auto engine(){return std::make_unique<Engine>();}
int main(){
 auto e=engine();auto write=[&](int i,float v){e->setParameterValue(i,v);};auto b=e->book();
 static_assert(ex::first>parameterCount);assert(ex::first==parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots))+pm::model::count);
 ex::Draft d;d.load(b,60,0);auto initial=d.recipe;d.edit(ex::Angle,32);assert(d.recipe[ex::X]==initial[ex::X]&&d.recipe[ex::Y]==initial[ex::Y]);assert(!b.edited(0));
 d.createProfile=true;d.profileName="My mouth";d.createLayout=true;d.layoutName="My layout";assert(d.save(b,write));
 b=e->book();assert(b.layout()==5&&b.route(60).index==8&&b.route(60).part==0);assert(b.recipe(8)[ex::Angle]==32);assert(!b.edited(0));assert(!b.routeAt(0,60).assigned());
 char name[25];b.name({0,8},name);assert(std::string(name)=="My mouth");b.layoutName(5,name);assert(std::string(name)=="My layout");
 auto restored=engine();for(int i=0;i<parameterCount;i++)restored->setParameterValue(i,e->a[i]);for(int i=ex::first;i<ex::end;i++)restored->setParameterValue(i,e->getParameterValue(i));assert(restored->book().layout()==5&&restored->book().recipe(8)[ex::Angle]==32);
 d.load(b,60,0);d.createProfile=true;d.profileName="my mouth";auto before=e->executionData;assert(!d.save(b,write));assert(!std::memcmp(&before,&e->executionData,sizeof before));
 // An invalid layout must not partially write an otherwise valid profile copy.
 d.profileName="Another mouth";d.createLayout=true;d.layoutName="Studio";assert(!d.save(b,write));assert(!std::memcmp(&before,&e->executionData,sizeof before));
 ex::Recipe q=initial;q.v[ex::Grip]=80;q.v[ex::ReleaseDelay]=10;q.v[ex::Release]=100;q.v[ex::GripRemaining]=25;
 assert(q.gripAt(5)==80&&q.gripAt(110)==20);double linear=q.gripAt(35);q.v[ex::ReleaseCurve]=1;assert(q.gripAt(35)<linear);q.v[ex::ReleaseCurve]=2;assert(q.gripAt(35)>linear);
 q.v[ex::ReleaseOn]=0;assert(q.gripAt(2000)==80);q.v[ex::ReleaseOn]=1;q.v[ex::Release]=0;assert(q.gripAt(10)==20);
 // The sound path uses the same curve and holds the explicit start, not the global grip.
 for(int curve=0;curve<3;curve++){
  auto voice=engine();voice->voices[0].configure(48000);q.v[ex::Release]=100;q.v[ex::ReleaseCurve]=curve;q.v[ex::XVar]=q.v[ex::YVar]=q.v[ex::AngleVar]=q.v[ex::GripVar]=q.v[ex::ReleaseVar]=0;
  voice->execute(0,q,0,.8,48000);for(int i=0;i<1200;i++)voice->voices[0].tick(48000,1);
  assert(std::abs(voice->voices[0].opening.grip*100-q.gripAt(25))<1e-6);
  assert(voice->voices[0].point.x==q[ex::X]&&voice->voices[0].point.y==q[ex::Y]);
 }
 auto v=engine();q.v[ex::Technique]=2;q.v[ex::SecondDelay]=18;v->execute(0,q,0,.8,48000);assert(v->voices[0].executionSecond==865);v->hit(0,4,.8,48000);assert(v->voices[0].executionSecond==0);
 // Exact delay boundary and zero-time opening must not leave a stuck hold.
 auto instant=engine();q.v[ex::Release]=0;q.v[ex::ReleaseDelay]=10;q.v[ex::Technique]=0;
 instant->execute(0,q,0,.8,48000);for(int i=0;i<481;i++)instant->voices[0].tick(48000,1);
 assert(std::abs(instant->voices[0].opening.grip-.2)<1e-8);
 // Contact controls alter excitation, never the selected surface coordinates.
 auto render=[&](int technique,int point){auto e=engine();e->voices[0].configure(48000);auto r=q;r.v[ex::Grip]=0;r.v[ex::Technique]=technique;r.v[ex::ContactPoint]=point;
  e->execute(0,r,0,.8,48000);std::vector<double> audio;for(int i=0;i<5000;i++)audio.push_back(e->voices[0].tick(48000,1));return audio;};
 assert(render(0,0)!=render(1,0));assert(render(0,0)!=render(0,2));assert(render(0,0)!=render(2,0));
 // Fixed velocity ignores incoming note strength, and choke never deposits a new pulse.
 q.v[ex::Technique]=0;q.v[ex::VelocitySource]=1;q.v[ex::Velocity]=81;q.v[ex::VelocityVar]=0;v->execute(0,q,0,.1,48000);assert((v->voices[0].hitCode&127)==81);
 q.v[ex::Action]=1;v->execute(0,q,0,.9,48000);for(auto& row:v->voices[0].impacts)for(double x:row)assert(x==0);
 std::cout<<"Execution profile persistence, isolation, independence, curves, audition and choke passed\n";
}
