// SPDX-License-Identifier: MIT
// Browser presentation adapter. Native parameter IDs, profiles and audition
// targets remain owned by Foundry; no DSP or saved-state format is duplicated.
void browserLayout(bool catalog) override {
    EM_ASM({Module.foundryLayout=({bell:$0,count:$1,max:$2,profile:$3,gesture:$4,grip:$5,shape:$6,xDepth:$7,yDepth:$8,velocityDepth:$9,parameterCount:$10,groups:{},slots:[]});},
        wk.bell,slots(wk.a),maxSlots,int(wk.values()[6]),gestureId(wk.bell),wk.base()+8,shapeId(wk.bell),
        Depths::id(TargetX,wk.bell),Depths::id(TargetY,wk.bell),Depths::id(Velocity,wk.bell),parameterCount);
    const auto& target=wk.strikes.targets[wk.bell];
    EM_ASM({Object.assign(Module.foundryLayout,{x:$0,y:$1,velocity:$2,face:$3,rack:!!$4,vibration:!!$5,view:$6});},
        target.point.x,target.point.y,target.velocity,target.point.face,wk.rack,pose.vibrate,wk.view);
    for(int b=0;b<slots(wk.a);++b){
        int p=int(wk.a[baseFor(b)+6]);
        EM_ASM({Module.foundryLayout.slots.push({profile:$0,code:UTF8ToString($1),name:UTF8ToString($2)});},p,ui::codes[p],bells[p].name);
    }
    if(catalog){
        EM_ASM({Module.foundryLayout.profiles=[];});
        for(int i=0;i<bellCount;++i){int p=bellOrder[i];
            EM_ASM({Module.foundryLayout.profiles.push({id:$0,name:UTF8ToString($1)});},p,bells[p].name);
        }
        EM_ASM({Module.foundryLayout.gestures=[];});
        for(auto name:gestureNames)EM_ASM({Module.foundryLayout.gestures.push(UTF8ToString($0));},name);
    }
    int saved=wk.page;
    for(int page=0;page<=16;++page){
        if(page==6||page==12||page==13)continue;
        wk.page=page;
        for(int row=0;row<7;++row){int id=page?wk.id(row):wk.base()+rows[row];
            EM_ASM({(Module.foundryLayout.groups[$0]||(Module.foundryLayout.groups[$0]=[])).push(String($1));},page,id);
        }
    }
    wk.page=saved;
    EM_ASM({Module.onLayout(Module.foundryLayout);});
}
void browserAction(int action,float value,float other) override {
    if(!std::isfinite(value)||!std::isfinite(other))return;
    switch(action){
    case 0: // Select a slot, or add the next one.
        if(value<0||value>=int(maxSlots))return;
        wk.bell=int(value);
        if(wk.bell>=slots(wk.a))commit(slotsId,wk.bell+1);
        wk.clampSelection();break;
    case 1: {
        int n=std::clamp(int(value),1,int(maxSlots));
        if(n>slots(wk.a))wk.bell=n-1;
        commit(slotsId,n);
        if(wk.a[160]!=4&&(int(wk.a[160])>=5?int(wk.a[160])-1:int(wk.a[160]))>=n)commit(160,0);
        wk.clampSelection();break;
    }
    case 2: commit(wk.base()+6,value);break;
    case 3: commit(wk.base()+6,stepProfile(int(wk.values()[6]),value<0?-1:1));break;
    case 4: wk.strikes.targets[wk.bell].set(0,value);wk.strikes.targets[wk.bell].set(1,other);break;
    case 5: wk.strikes.targets[wk.bell].set(2,value);break;
    case 6: {
        if(value<1||value>3)return;
        const auto area=value==2?ui::sideView:value==3?ui::bendView:ui::frontView;
        wk.stageControl(pose,area.cx(),area.cy());break;
    }
    case 7: audition(wk.strikes.hit(wk.bell,value!=0));return;
    case 8: if(!wk.rack)pose.resetView();wk.rack=!wk.rack;break;
    case 9: pose.resetView();break;
    case 10: pose.vibrate=!pose.vibrate;break;
    case 11: wk.view=wk.view==2?1:2;break;
    default:return;
    }
    values=wk.values();active=-1;preview();repaint();
}
