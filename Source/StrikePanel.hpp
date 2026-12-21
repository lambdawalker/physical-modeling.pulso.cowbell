// SPDX-License-Identifier: MIT
#pragma once
#include "EditorLayout.hpp"

// Audition settings live in the editor. They never enter the host parameter
// list, the kit file, or any of the sixteen incoming MIDI aim states.
struct StrikePanel {
    using Contact=foundry::Contact;
    using Areas=foundry::Areas;
    struct Target {
        Contact point{Areas::front,64,64};
        int velocity=112;
        bool preview=false;
        int value(int field)const{return field==0?point.x:field==1?point.y:velocity;}
        void set(int field,float v){
            int n=int(std::lround(std::clamp(v,field==2?1.f:0.f,127.f)));
            if(field==2)velocity=n;
            else{
                (field==0?point.x:point.y)=static_cast<unsigned char>(n);
                preview=true;
            }
        }
    } targets[maxSlots];

    // The two step-editor entries occupy total and total+1.
    static constexpr int firstEntry=total+2;
    int drag=-1,editingBell=0;
    pm::ui::Turn turn;
    bool press(int bell,int x,int y,pm::ui::Entry& input,bool play){
        if(!play)return false;
        auto dial=pm::ui::auditionDial();
        if(!dial.contains(x,y))return false;
        editingBell=bell;
        if(!dial.start(input,firstEntry+2,x,y)){
            drag=2;
            turn={y,float(targets[bell].velocity)};
        }
        return true;
    }
    bool move(int y){
        if(drag<0)return false;
        targets[editingBell].set(drag,turn.value(y,drag==2?1:0,127));
        return true;
    }
    foundry::SurfaceStrike hit(int bell,bool muted){
        auto& t=targets[bell];
        t.preview=false;
        int action=t.point.y<=6?(muted?3:0):(muted?1:2);
        return {5*bell+action,t.velocity,t.point};
    }
    void paint(ui::Painter& g,int bell)const{
        using namespace ui;
        const auto& t=targets[bell];
        g.frame(strikePanel,surface,10);
        for(auto r:{frontView,bendView,sideView}){
            bool front=r.y==frontView.y,bend=r.y==bendView.y;
            bool active=t.point.face==(front?Areas::front:bend?Areas::bend:Areas::side);
            g.frame(r,active?teal:raised,5);auto color=active?ink:sand;int x=r.cx(),y=r.cy();
            if(front){g.arc(x,y,7,0,6.283185307179586,color,2);g.arc(x,y,2,0,6.283185307179586,color,2);}
            else if(bend){g.line(x-7,y+6,x-2,y-2,color,2);g.line(x-2,y-2,x+7,y-5,color,2);g.line(x+3,y-8,x+7,y-5,color,2);g.line(x+7,y-5,x+5,y-1,color,2);}
            else {g.line(x-8,y,x+3,y,color,2);g.line(x,y-4,x+4,y,color,2);g.line(x+4,y,x,y+4,color,2);g.line(x+7,y-7,x+7,y+7,color,2);}
        }
        g.frame(strikeButton,raised,6,amber);
        int x=strikeButton.cx(),y=strikeButton.cy();
        g.line(x-7,y+8,x+3,y-3,amber,3);g.line(x-2,y-7,x+7,y+1,amber,3);g.line(x+1,y-10,x+10,y-2,amber,3);g.line(x-2,y-7,x+1,y-10,amber,2);g.line(x+7,y+1,x+10,y-2,amber,2);
    }
};
