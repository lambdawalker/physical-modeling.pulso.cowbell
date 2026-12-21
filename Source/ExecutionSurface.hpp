// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "vendor/pulso/common/include/pm/play/execution_model.hpp"

namespace foundry::execution {
// Unfolded playable outer rings of pulso/art/cowbells.hpp. X is a fraction of
// each row's width, not a Cartesian offset; toggling views never edits X/Y.
struct SurfaceMap {
 inline static constexpr float height[]={1,.801105f,.441989f,.0497237f,.0331492f,.0110497f,0};
 inline static constexpr float width[]={.423f,.51f,.675f,.85f,.865f,.865f,.85f};
 inline static constexpr float depth[]={.235f,.28f,.36f,.45f,.456f,.456f,.445f};
 static double rowWidth(int face,int row){return face==1?1:face==2?(depth[row]-.20)/(.456-.20):(width[row]-.20)/(.865-.20);}
 static double span(int face,double y){
  y=std::clamp(y,0.,1.);int row=0;while(row<5&&y<height[row+1])row++;
  double t=(height[row]-y)/(height[row]-height[row+1]);return rowWidth(face,row)+(rowWidth(face,row+1)-rowWidth(face,row))*t;
 }
 static pm::execution::Surface descriptor(int face){
  pm::execution::Surface s;s.shape=pm::execution::SurfaceShape::trapezoid;s.topWidth=rowWidth(face,0);s.bottomWidth=rowWidth(face,6);
  for(int row=0;row<7;row++)s.rows.push_back({height[row],rowWidth(face,row)});return s;
 }
 static double project(int face,double x,double y,bool shaped){return .5+(x-.5)*(shaped?span(face,y):1);}
 static double inverse(int face,double x,double y,bool shaped){return std::clamp(.5+(x-.5)/(shaped?span(face,y):1),0.,1.);}
};
}
