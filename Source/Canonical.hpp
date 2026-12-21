// SPDX-License-Identifier: MIT
#pragma once
#include "ExecutionProfile.hpp"
namespace foundry::canonical {
inline constexpr float malletHardness[]={72,35,89,14};
// Stable public IDs remain loadable. This inventory is consumed by native and
// HTML presentation; retiring a control never renumbers unrelated automation.
inline bool retired(int id){
 if(id<0)return true;
 int bell=slotOf(id),field=fieldOf(id);
 if(bell>=0){
  for(int old:{3,7,8,14,30,38})if(field==old)return true;
 }
 if(id>=gestureStart&&id<total)return gestureField(id)!=lipRadius;
 if((id>=extension&&id<standId)||(id>=extraParts&&id<extraGrid)){int f=(partAlias(id)-extension)%perBell;return f==releaseId||f==doubleId||f==glanceId||f==bleedId;}
 if(id>=164&&id<=166)return true;
 if(id==styleId||(id>=spaceId&&id<=roomPan))return true;
 if(Depths::depth(id)){
  int source=Depths::source(id);
  if(source>=100&&source<TargetX&&retired(rackSource(Depths::part(id),source)))return true;
  if(source==30)return true;
 }
 constexpr int model=execution::first-pm::model::count;
 if(id>=model&&id<execution::first){int f=id-model;return f==pm::model::contact||f==pm::model::matter||f==pm::model::irLevel||f==pm::model::polar||(f>=pm::model::mass&&f<=pm::model::tension);}
 return false;
}
}
