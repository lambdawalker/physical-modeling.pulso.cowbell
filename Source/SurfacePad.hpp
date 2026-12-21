// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/surface_pad.hpp"
#include "vendor/pulso/common/include/pm/ui/point_pad.hpp"
#include "ExecutionSurface.hpp"
// Compatibility adapter for the existing dock's local entry IDs.
struct SurfacePad:pm::ui::SurfacePad {
 using Base=pm::ui::SurfacePad;using Rect=pm::ui::Rect;using Data=pm::ui::PointPad::Data;
 bool open=false,surfaceShape=false,audition=false;int face=0,part=0;double rotation=0;
 static constexpr Rect compact{28,645,232,133},shapeToggle{28,747,30,30},close{204,654,18,18};
 static constexpr Rect number(int i){return {83+i*65,756,60,20};}
 static constexpr Rect tool(int i){return {28,645+i*34,30,30};}
 SurfacePad(){box=compact;physical=false;}
 Rect plotArea(bool)const{return plot();}
 std::pair<int,int> project(double x,double y)const{auto p=plot();auto q=pm::ui::SurfaceMap{foundry::execution::SurfaceMap::descriptor(face),surfaceShape}.forward(x,y);return {p.x+int(std::lround(q.x*(p.w-1))),p.y+int(std::lround((1-q.y)*(p.h-1)))};}
 State state(Data d)const{return {foundry::execution::SurfaceMap::descriptor(face),face,3,d.x.value,d.y.value,d.x.amount,d.y.amount,rotation,bool(d.shape)};}
 template<class Write>void event(Event event,double value,double other,Data d,Write write){switch(event){
 case Position:write(d.x.id,value);write(d.y.id,other);break;
 case Variation:write(d.x.depth,value);write(d.y.depth,other);break;
 case Rotation:write(d.x.id+5,value);break;
 case Shape:write(d.shapeId,value);break;
 case Face:write(d.x.id+7,value);break;
 case Audition:audition=true;break;}}
 void paint(pm::ui::theme::Brush& g,const pm::ui::Entry& input,Data d,bool=false){physical=surfaceShape;settings=open;Base::paint(g,state(d));if(!open)for(int i=0;i<2;i++){auto axis=i?d.y:d.x;if(input.editing(axis.id,pm::ui::Entry::Value)){char value[24];std::snprintf(value,sizeof value,"%c %.0f",i?'Y':'X',double(axis.value));input.field(g,number(i),value,pm::ui::theme::amber);}}}
 template<class Write>bool move(int x,int y,Data d,Write write){return Base::move(x,y,state(d),[&](Event e,double v,double o){event(e,v,o,d,write);});}
 template<class Write>bool down(int x,int y,bool right,Data d,pm::ui::Entry& input,Write write){physical=surfaceShape;settings=open;part=d.part;if(!open)for(int i=0;i<2;i++)if(number(i).contains(x,y)){input.begin((i?d.y:d.x).id,pm::ui::Entry::Value);return true;}bool used=Base::down(x,y,right,state(d),[&](Event e,double v,double o){event(e,v,o,d,write);},pm::ui::shiftDialDrag);surfaceShape=physical;open=settings;if(used)input.cancel();return used;}
};
