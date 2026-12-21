// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/point_pad.hpp"
#include "ExecutionSurface.hpp"

// Foundry's compact piano dock. The expanded editor retains the common
// precision controls; both views edit the same normalized point and spread.
struct SurfacePad : pm::ui::PointPad {
    using Base=pm::ui::PointPad;
    using Rect=pm::ui::Rect;
    bool surfaceShape=false;
    int face=0,originX=0,originY=0;
    float originVX=0,originVY=0;
    static constexpr Rect compact{24,645,192,136};
    static constexpr Rect tool(int i){return {28,645+35*i,28,28};}
    static constexpr Rect number(int i){return {80+65*i,756,65,20};}
    constexpr Rect area(bool big)const{return big?Base::area(true):Rect{80,645,132,132};}
    constexpr Rect plotArea(bool big)const{return big?Base::plotArea(true):area(false).inset(5);}
    static constexpr Rect shapeToggle{28,750,28,28};
    std::pair<int,int> project(double x,double y)const{
        auto r=plotArea(false);
        return {r.x+int(std::lround((r.w-1)*foundry::execution::SurfaceMap::project(face,std::clamp(x,0.,1.),std::clamp(y,0.,1.),surfaceShape))),r.y+int(std::lround((r.h-1)*(1-std::clamp(y,0.,1.))))};
    }
    void paint(pm::ui::theme::Brush& g,const pm::ui::Entry& input,Data d,bool big=false)const{
        if(big){Base::paint(g,input,d,true);return;}
        using namespace pm::ui::theme;
        for(int i=0;i<4;i++){
            auto r=tool(i);bool active=i<2?d.shape==i:i==2?open:surfaceShape;
            g.frame(r,active?teal:raised,5);unsigned color=active?ink:sand;
            if(i<2)outline(g,i,r.cx(),r.cy(),8,7,r,color,true);
            else if(i==2){g.line(r.x+7,r.y+21,r.x+21,r.y+7,color,2);g.line(r.x+12,r.y+7,r.x+21,r.y+7,color,2);g.line(r.x+21,r.y+7,r.x+21,r.y+16,color,2);}
            else {g.line(r.x+10,r.y+6,r.x+18,r.y+6,color,2);g.line(r.x+18,r.y+6,r.x+23,r.y+22,color,2);g.line(r.x+23,r.y+22,r.x+5,r.y+22,color,2);g.line(r.x+5,r.y+22,r.x+10,r.y+6,color,2);}
        }
        auto plot=plotArea(false);auto line=[&](double x0,double y0,double x1,double y1,unsigned color){auto a=project(x0,y0),b=project(x1,y1);g.line(a.first,a.second,b.first,b.second,color);};
        if(!surfaceShape)g.frame(area(false),well,5);
        else for(int row=0;row<plot.h;row++){double y=1-row/double(plot.h-1);line(0,y,1,y,well);}
        for(int j=0;j<7;j++)line(0,foundry::execution::SurfaceMap::height[j],1,foundry::execution::SurfaceMap::height[j],j==0||j==6?edge:0x15191b);
        line(0,.5,1,.5,edge);
        for(int j=0;j<=2;j++)for(int i=0;i<6;i++)line(j*.5,foundry::execution::SurfaceMap::height[i],j*.5,foundry::execution::SurfaceMap::height[i+1],edge);
        double x=d.x.normal(),y=d.y.normal(),rx=d.x.amount*.01,ry=d.y.amount*.01;
        for(int i=0;i<96;i+=2){
            auto point=[&](double n){double a=n*6.283185307179586/96,c=std::cos(a),s=std::sin(a);if(d.shape){double scale=std::max(std::abs(c),std::abs(s));c/=scale;s/=scale;}return std::pair{x+c*rx,y+s*ry};};
            if(rx||ry){auto a=point(i),b=point(i+1);line(a.first,a.second,b.first,b.second,teal);}
        }
        auto anchor=project(x,y);g.arc(anchor.first,anchor.second,7,0,6.283185307179586,amber,2);g.fill({anchor.first-2,anchor.second-2,4,4},amber,2);
        for(int i=0;i<2;i++){auto axis=i?d.y:d.x;char text[24];std::snprintf(text,sizeof text,"%c %.0f",i?'Y':'X',double(axis.value));if(input.editing(axis.id,pm::ui::Entry::Value))input.field(g,number(i),text,amber);else g.center(number(i),text,amber,pm::ui::smallBold);}
    }
    template<class Write>bool move(int x,int y,Data d,Write write)const{
        if(drag==3){auto r=plotArea(large);write(d.x.depth,std::clamp(originVX+(x-originX)*100.f/r.w,0.f,100.f));write(d.y.depth,std::clamp(originVY+(originY-y)*100.f/r.h,0.f,100.f));return true;}
        if(large)return Base::move(x,y,d,write);
        if(drag!=0)return false;
        auto r=plotArea(false);double fy=std::clamp((r.y+r.h-1-y)/double(r.h-1),0.,1.);
        double fx=foundry::execution::SurfaceMap::inverse(face,(x-r.x)/double(r.w-1),fy,surfaceShape);
        write(d.x.id,float(std::round(d.x.low+fx*(d.x.high-d.x.low))));write(d.y.id,float(std::round(d.y.low+fy*(d.y.high-d.y.low))));return true;
    }
    template<class Write>bool down(int x,int y,bool right,Data d,pm::ui::Entry& input,Write write){
        drag=-1;large=open&&panel().contains(x,y);
        if(large){
            if(pm::ui::shiftDialDrag&&area(true).contains(x,y)&&!right){part=d.part;drag=3;originX=x;originY=y;originVX=d.x.amount;originVY=d.y.amount;input.cancel();return true;}
            return Base::down(x,y,right,d,input,write);
        }
        if(!compact.contains(x,y)){open=false;return false;}
        part=d.part;input.cancel();
        for(int i=0;i<4;i++)if(tool(i).contains(x,y)){if(i<2)write(d.shapeId,i);else if(i==2)open=!open;else surfaceShape=!surfaceShape;return true;}
        for(int i=0;i<2;i++)if(number(i).contains(x,y)){input.begin((i?d.y:d.x).id,pm::ui::Entry::Value);return true;}
        if(area(false).contains(x,y)&&!right){drag=pm::ui::shiftDialDrag?3:0;originX=x;originY=y;originVX=d.x.amount;originVY=d.y.amount;if(!drag)move(x,y,d,write);}
        return true;
    }
};
