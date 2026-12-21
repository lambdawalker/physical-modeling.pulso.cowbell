// SPDX-License-Identifier: MIT
#include "Engine.hpp"
#include <cassert>
#include <memory>
struct Event {unsigned frame,size;unsigned char data[3];};
namespace ex=foundry::execution;
int main(){
 auto e=std::make_unique<Engine>();
 // Preset actions populate hardness, whereas full-state recall keeps an explicit override.
 e->setParameterValue(18,1);e->migrateLegacy();assert(e->a[2]==35);
 for(bool reverse:{false,true}){if(reverse){e->setParameterValue(18,2);e->setParameterValue(2,61);}else{e->setParameterValue(2,61);e->setParameterValue(18,2);}e->migrateLegacy();assert(e->a[2]==61);}
 // Combine legacy gain once; a second block must not add it again.
 e->setParameterValue(4,-8);e->setParameterValue(38,3);e->migrateLegacy();assert(e->a[4]==-5&&e->a[38]==3);e->migrateLegacy();assert(e->a[4]==-5);
 for(int i=0;i<4;i++){e->setParameterValue(38,3);e->migrateLegacy();assert(e->a[4]==-5);}
 auto recalled=std::make_unique<Engine>();recalled->executionData=e->executionData;recalled->setParameterValue(4,-5);recalled->setParameterValue(38,3);recalled->migrateLegacy();assert(recalled->a[4]==-5);
 e->setParameterValue(spaceId,2);e->setParameterValue(roomId,40);e->migrateLegacy();assert(e->a[spaceId]==0&&e->studio.global[pm::dsp::studio::impulse]==40);
 e->studio.global[pm::dsp::studio::impulse]=22;e->migrateLegacy();assert(e->studio.global[pm::dsp::studio::impulse]==22);
 // A released v344 profile record has no appended fields. Import its intent,
 // preserve names/layout offsets and prefer an explicitly saved new value.
 e->setParameterValue(ex::profileId(2,ex::Technique),2);e->setParameterValue(ex::profileId(2,ex::GlideSpeed),41);
 assert(e->book().recipe(2)[ex::MotionSpeed]==80);
 e->setParameterValue(ex::profileId(2,ex::MotionSpeed),1);assert(e->book().recipe(2)[ex::MotionSpeed]==0);
 e->setParameterValue(ex::profileId(3,ex::Technique),3);assert(e->book().recipe(3)[ex::FollowThrough]==80);
 e->setParameterValue(ex::profileId(3,ex::FollowThrough),21);assert(e->book().recipe(3)[ex::FollowThrough]==20);
 ex::Data reopened;std::copy_n(e->executionData.v,ex::legacySize,reopened.v);
 auto old=ex::book(e->a,slots(e->a),reopened);assert(old.recipe(2)[ex::MotionSpeed]==80);assert(old.recipe(3)[ex::FollowThrough]==80);
 reopened=e->executionData;auto current=ex::book(e->a,slots(e->a),reopened);assert(current.recipe(2)[ex::MotionSpeed]==0&&current.recipe(3)[ex::FollowThrough]==20);
 // Real restore ordering: normal parameters, an intervening audio callback,
 // then the appended marker. Running audio must not migrate partial state.
 auto interleaved=std::make_unique<Engine>();interleaved->setParameterValue(4,-5);interleaved->setParameterValue(38,3);
 float l[64]{},r[64]{};float* out[]={l,r};interleaved->run<Event>(nullptr,out,64,nullptr,0);
 interleaved->setParameterValue(ex::trimMigrationId(0),52);interleaved->activate();assert(interleaved->a[4]==-5);
}
