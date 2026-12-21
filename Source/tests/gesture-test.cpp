// SPDX-License-Identifier: MIT
// Named techniques are data migration only. Physical contact is bounded and
// combines independently with the profile's hand envelope.
#include "voice.inc"
#include <cassert>
#include <memory>
namespace ex=foundry::execution;
int main(){
 for(int rate:{44100,48000,96000})for(int rebound:{0,50,100})for(int acceleration:{0,80,200}){
  auto e=std::make_unique<Engine>();e->setParameterValue(21,rebound);
  auto q=e->book().recipe(0);q.v[ex::XVar]=q.v[ex::YVar]=0;q.v[ex::FollowThrough]=acceleration;q.v[ex::Grip]=85;q.v[ex::Release]=60;
  e->voices[0].configure(rate);e->execute(0,q,-1,.8,rate);auto& v=e->voices[0];
  assert(v.contacts.count>=1&&v.contacts.count<=8);
  if(!rebound||!acceleration)assert(v.contacts.count==1);
  else assert(v.contacts.count>1);
  double start=v.opening.grip;
  for(int i=0;i<rate/5;i++){double sample=v.tick(rate,1);assert(std::isfinite(sample));}
  assert(v.opening.grip<start*.01);
  q.v[ex::Action]=1;e->execute(0,q,-1,1,rate);assert(v.contacts.count==0);
  for(auto& frame:v.impacts)for(double sample:frame)assert(sample==0);
 }
}
