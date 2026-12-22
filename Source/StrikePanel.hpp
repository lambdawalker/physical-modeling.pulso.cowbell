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
        bool preview=false,local=false;
        float spreadX=0,spreadY=0,rotation=0;int variationShape=0;
        int value(int field)const{return field==0?point.x:field==1?point.y:velocity;}
        void set(int field,float v){
            if(field>=3){local=true;if(field==3)spreadX=std::clamp(v,0.f,100.f);else if(field==4)spreadY=std::clamp(v,0.f,100.f);else if(field==5)rotation=std::clamp(v,0.f,179.f);else if(field==6)variationShape=v!=0;else if(field==7)point.face=v<1?Areas::front:v<2?Areas::bend:Areas::side;preview=true;return;}
            int n=int(std::lround(std::clamp(v,field==2?1.f:0.f,127.f)));
            if(field==2)velocity=n;
            else{
                (field==0?point.x:point.y)=static_cast<unsigned char>(n);
                preview=local=true;
            }
        }
    } targets[maxSlots];

    // The two step-editor entries occupy total and total+1.
    static constexpr int firstEntry=total+2;
    int drag=-1,editingBell=0;
    pm::ui::Turn turn;
    bool press(int bell,int x,int y,pm::ui::Entry& input,bool play,int velocitySlot){
        if(!play)return false;
        auto dial=pm::ui::playDial(velocitySlot);
        dial.cc={};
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
        (void)bell;
        g.frame(strikePanel,surface,10);

    }
};
