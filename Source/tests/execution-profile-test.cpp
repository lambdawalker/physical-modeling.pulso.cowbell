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
 auto v=engine();q.v[ex::Technique]=2;q.v[ex::SecondDelay]=18;v->execute(0,q,0,.8,48000);assert(v->voices[0].contacts.count==1);v->hit(0,4,.8,48000);assert(v->voices[0].contacts.count==0);
 // Exact delay boundary and zero-time opening must not leave a stuck hold.
 auto instant=engine();q.v[ex::Release]=0;q.v[ex::ReleaseDelay]=10;q.v[ex::Technique]=0;
 instant->execute(0,q,0,.8,48000);for(int i=0;i<481;i++)instant->voices[0].tick(48000,1);
 assert(std::abs(instant->voices[0].opening.grip-.2)<1e-8);
 // Contact controls alter excitation, never the selected surface coordinates.
 auto render=[&](int technique,int point){auto e=engine();e->voices[0].configure(48000);auto r=q;r.v[ex::Grip]=0;r.v[ex::Technique]=technique;r.v[ex::ContactPoint]=point;
  e->execute(0,r,0,.8,48000);std::vector<double> audio;for(int i=0;i<5000;i++)audio.push_back(e->voices[0].tick(48000,1));return audio;};
 assert(render(0,0)==render(1,0));assert(render(0,0)!=render(0,2));assert(render(0,0)==render(2,0));
 // Fixed velocity ignores incoming note strength, and choke never deposits a new pulse.
 q.v[ex::Technique]=0;q.v[ex::VelocitySource]=1;q.v[ex::Velocity]=81;q.v[ex::VelocityVar]=0;v->execute(0,q,0,.1,48000);assert((v->voices[0].hitCode&127)==81);
 q.v[ex::Action]=1;v->execute(0,q,0,.9,48000);for(auto& row:v->voices[0].impacts)for(double x:row)assert(x==0);
 // Closing, hold and opening are sequential stages of one hand contact.
 q.v[ex::Action]=0;q.v[ex::CloseOn]=1;q.v[ex::CloseDelay]=20;q.v[ex::CloseTime]=80;q.v[ex::CloseCurve]=0;
 q.v[ex::Grip]=80;q.v[ex::ReleaseOn]=1;q.v[ex::ReleaseDelay]=40;q.v[ex::Release]=100;q.v[ex::ReleaseCurve]=0;q.v[ex::GripRemaining]=25;
 assert(q.gripAt(10)==0&&q.gripAt(60)==40&&q.gripAt(120)==80&&q.gripAt(240)==20);
 for(int curve=0;curve<3;curve++){
  q.v[ex::CloseCurve]=curve;ex::GripEnvelope hand;hand.start(q,.2);
  for(int i=0;i<240;i++){hand.advance(.001);assert(std::abs(hand.grip*100-q.gripAt(i+1,80,20))<1e-6);}
 }
 // Choke starts from the live grip, keeps the ringing mode state, and uses
 // the very same envelope. No fixed choke decay or new excitation is applied.
 auto ch=engine();ch->voices[0].configure(48000);auto hit=initial;hit.v[ex::Grip]=0;ch->execute(0,hit,0,.8,48000);
 for(int i=0;i<1000;i++)ch->voices[0].tick(48000,1);
 const double ringing=ch->voices[0].bank[0].x;q.v[ex::Action]=1;q.v[ex::ReleaseOn]=0;q.v[ex::GripVar]=q.v[ex::ReleaseVar]=0;
 ch->execute(0,q,0,.8,48000);assert(ch->voices[0].bank[0].x==ringing);assert(ch->voices[0].contacts.count==0);
 for(auto& row:ch->voices[0].impacts)for(double x:row)assert(x==0);
 for(int i=0;i<4800;i++)ch->voices[0].tick(48000,1);assert(std::abs(ch->voices[0].opening.grip-.8)<1e-6);
 // The fifth note on the default map closes the hand even when the
 // preceding key used an open strike. Its envelope then holds the grip.
 auto stop=engine();
 stop->voices[0].configure(48000);
 stop->hit(0,0,.7,48000);
 for(int i=0;i<576;++i)stop->voices[0].tick(48000,1);
 stop->hit(0,4,.9,48000);
 for(int i=0;i<4800;++i)stop->voices[0].tick(48000,1);
 assert(stop->voices[0].opening.grip>.99);
 // Legacy choke profiles ignored even explicitly stored zero pressure.
 auto legacy=engine();legacy->executionData.set(ex::profileId(9,ex::Action),2);legacy->executionData.set(ex::profileId(9,ex::Grip),1);
 assert(legacy->book().recipe(9)[ex::Grip]==100&&legacy->book().recipe(9)[ex::CloseTime]==18);
 legacy->executionData.set(ex::profileId(9,ex::CloseOn),1);assert(legacy->book().recipe(9)[ex::Grip]==0);
 // Released motion words and migration markers must keep their exact IDs.
 for(int profile=0;profile<16;profile++)assert(ex::profileId(profile,ex::GripArea)==ex::first+ex::legacySize+profile*6+5);
 assert(ex::trimMigrationId(0)==ex::first+ex::legacySize+16*6);
 d.load(b,60,0);for(int f=ex::WithdrawOn;f<ex::Fields;f++)d.edit(f,ex::specs[f].high);assert(d.save(b,write));
 auto recalled=b.recipe(d.profile);for(int f=ex::WithdrawOn;f<ex::Fields;f++)assert(recalled[f]==ex::specs[f].high);
 std::cout<<"Execution profile persistence, isolation, independence, curves, audition and choke passed\n";
}
