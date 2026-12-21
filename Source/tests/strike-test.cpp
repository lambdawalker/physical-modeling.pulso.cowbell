// SPDX-License-Identifier: MIT
#include "voice.inc"
#include <cassert>
#include <memory>
namespace ex=foundry::execution;
static std::vector<float> render(int bell,int grip,int variation=0,int angle=0){
 auto e=std::make_unique<Engine>();e->setParameterValue(6,bell);e->setParameterValue(163,0);
 for(int id:variations)e->setParameterValue(id,0);
 auto q=e->book().recipe(0);q.v[ex::XVar]=variation;q.v[ex::YVar]=q.v[ex::AngleVar]=0;
 q.v[ex::Grip]=grip;q.v[ex::ReleaseOn]=0;q.v[ex::Angle]=angle;
 std::vector<float> l(12000),r(12000);float* out[]={l.data(),r.data()};
 e->executionPreviews.push({0,q});e->run<MidiEvent>(nullptr,out,l.size(),nullptr,0);
 for(float x:l)assert(std::isfinite(x)&&std::abs(x)<=1);
 return l;
}
static double power(const std::vector<float>& x,int from,int to){double v=0;for(int i=from;i<to;i++)v+=x[i]*x[i];return v;}
int main(){
 for(int i=0;i<bellCount;i++){
  auto open=render(i,0),closed=render(i,85),angled=render(i,0,0,45),spread=render(i,0,50);
  assert(power(open,0,12000)>1e-6);
  assert(power(closed,4800,9600)<power(open,4800,9600)*.3);
  assert(open!=angled&&open!=spread);
  assert(open==render(i,0));
 }
}
