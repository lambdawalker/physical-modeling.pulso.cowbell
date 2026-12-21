// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include <cassert>
#include <cstdio>
#include <memory>
struct Event {unsigned frame,size;unsigned char data[3];};
int main(){for(int rate:{48000,96000})for(int bells:{4,13}){
 auto e=std::make_unique<Engine>();e->studio.options.setup(pm::model::bell,0);e->setParameterValue(slotsId,bells);
 float l[128]{},r[128]{};float* out[]={l,r};Event events[13];
 for(int b=0;b<bells;b++){events[b]={0,3,{144,(unsigned char)(60+b*5),112}};e->setParameterValue(baseFor(b)+21,80);e->studio.slot[b][pm::dsp::studio::polarB]=1;}
 e->activate();double power=0;auto start=std::chrono::steady_clock::now();
 for(int t=0;t<rate*2;t+=128){e->run(nullptr,out,128,events,t%(128*48)==0?bells:0,rate);for(float x:l){assert(std::isfinite(x)&&std::abs(x)<=1);power+=x*x;}}
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();assert(power>0);
 printf("%d bells, A+B physical mics, %d Hz: 2 s audio in %.1f ms (%.1f%% of one CPU)\n",bells,rate,ms,ms/20);
}}
