// SPDX-License-Identifier: MIT
#include "voice.inc"
#include <cassert>
#include <memory>
namespace ex=foundry::execution;
namespace md=pm::model;
static auto make(){auto e=std::make_unique<Engine>();e->studio.options.setup(md::bell,ex::first-md::count);auto& o=e->studio.options;
 o.set(md::human,0);o.set(md::profiles,0);o.set(md::sources,0);
 for(int id:variations)e->setParameterValue(id,0);return e;}
static ex::Recipe exact(Engine& e){auto q=e.book().recipe(0);q.v[ex::XVar]=q.v[ex::YVar]=q.v[ex::AngleVar]=q.v[ex::VelocityVar]=0;return q;}
int main(){
 auto e=make();auto q=exact(*e);auto& o=e->studio.options;o.set(md::hands,1);o.set(md::alternate,1);o.set(md::leftPower,70);o.set(md::rightPower,100);
 e->execute(0,q,-1,.7,48000);int first=e->voices[0].hitCode&127;auto hand=e->studio.player.last;
 e->studio.player.time+=9600;e->voices[0].age=9600;e->execute(0,q,-1,.7,48000);
 assert(e->studio.player.last!=hand&&int(e->voices[0].hitCode&127)<first);
 // Each incoming strike advances the player once. Incidental contacts cannot.
 auto before=e->studio.player.last;e->setParameterValue(21,100);q.v[ex::FollowThrough]=100;e->execute(0,q,-1,.7,48000);assert(e->studio.player.last!=before);
 before=e->studio.player.last;for(int i=0;i<6000;i++)e->voices[0].tick(48000,1);assert(e->studio.player.last==before);
 // A single canonical stage retains unique fatigue, accent and momentum.
 e=make();q=exact(*e);e->setParameterValue(169,100);int start=0,end=0;
 for(int i=0;i<32;i++){e->voices[0].age=7200;e->execute(0,q,-1,.7,48000);int v=e->voices[0].hitCode&127;if(!i)start=v;end=v;}
 assert(end<start*.7);
 e=make();q=exact(*e);e->setParameterValue(167,100);e->voices[0].age=48000;e->execute(0,q,-1,.6,48000);start=e->voices[0].hitCode&127;
 e->voices[0].age=4800;e->execute(0,q,-1,.6,48000);assert(int(e->voices[0].hitCode&127)>start);
}
