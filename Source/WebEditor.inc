// SPDX-License-Identifier: MIT
// Browser presentation adapter. Native parameter IDs, profiles and audition
// targets remain owned by Foundry; no DSP or saved-state format is duplicated.
pm::ui::KeyEditor browserKeyEditor;
void browserLayout(bool catalog) override {
    EM_ASM({Module.foundryLayout=({bell:$0,count:$1,max:$2,profile:$3,gesture:$4,grip:$5,shape:$6,xDepth:$7,yDepth:$8,velocityDepth:$9,parameterCount:$10,groups:{},slots:[]});},
        wk.bell,slots(wk.a),maxSlots,int(wk.values()[6]),gestureId(wk.bell),wk.base()+8,shapeId(wk.bell),
        Depths::id(TargetX,wk.bell),Depths::id(TargetY,wk.bell),Depths::id(Velocity,wk.bell),parameterCount);
    const auto& target=wk.strikes.targets[wk.bell];
    EM_ASM({Object.assign(Module.foundryLayout,{x:$0,y:$1,velocity:$2,face:$3,rack:!!$4,vibration:!!$5,view:$6});},
        target.point.x,target.point.y,target.velocity,target.point.face,wk.rack,pose.vibrate,wk.view);
    EM_ASM({Module.foundryLayout.camera=({yaw:$0,pitch:$1,zoom:$2,x:$3,y:$4,rack:!!$5});},pose.yaw,pose.pitch,pose.zoom,pose.pan.x,pose.pan.y,wk.rack);
    if(browserKeyEditor.open()){
        auto b=wk.book();auto r=browserKeyEditor.selection(b);auto p=b.read(r);auto k=b.type(r.part);char name[24];b.name(r,name);
        EM_ASM({Module.foundryLayout.key=({note:$0,part:$1,profile:$2,name:UTF8ToString($3),route:$4,layout:$5,mode:$6,full:!!$7,profiles:[],fields:[]});},browserKeyEditor.note,r.part,r.index,name,b.route(browserKeyEditor.note).code(),b.layout(),b.mode(),browserKeyEditor.full);
        for(int i=0;i<16;i++){b.name({r.part,i},name);EM_ASM({Module.foundryLayout.key.profiles.push(UTF8ToString($0));},name);}
        for(int i=0;i<pm::play::Fields;i++){
            EM_ASM({Module.foundryLayout.key.fields.push({value:$0,max:$1,choices:[]});},p.v[i],pm::play::maximum(k,pm::play::Field(i)));
            if(i==pm::play::Gesture||i==pm::play::Face)for(int j=0;j<=pm::play::maximum(k,pm::play::Field(i));j++){
                const char* label=i==pm::play::Gesture?pm::play::gesture(k,j):pm::play::surface(k,j);
                EM_ASM({Module.foundryLayout.key.fields[$0].choices.push(UTF8ToString($1));},i,label);
            }
        }
    }
    for(int b=0;b<slots(wk.a);++b){
        int p=int(wk.a[baseFor(b)+6]);
        EM_ASM({Module.foundryLayout.slots.push({profile:$0,code:UTF8ToString($1),name:UTF8ToString($2)});},p,ui::codes[p],bells[p].name);
    }
    if(catalog){
        EM_ASM({Module.foundryLayout.fxEnd=$0;Module.foundryLayout.modelStart=$1;},parameterCount+int(pm::dsp::studio::microphone),parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots)));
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
    if(catalog){
        EM_ASM({Module.foundryLayout.categoryIds={};});
        int bell=wk.bell;
        for(wk.bell=0;wk.bell<int(maxSlots);wk.bell++)for(int page=0;page<=16;page++){
            if(page==6||page==12||page==13)continue;
            wk.page=page;
            for(int row=0;row<7;row++){int id=page?wk.id(row):wk.base()+rows[row];
                EM_ASM({(Module.foundryLayout.categoryIds[$0]||(Module.foundryLayout.categoryIds[$0]=[])).push(String($1));},page,id);
            }
            if(page==0)EM_ASM({Module.foundryLayout.categoryIds[0].push(String($0));},gestureId(wk.bell));
        }
        wk.bell=bell;wk.page=saved;
    }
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
    // Restore the camera without toggling/resetting it as the toolbar does.
    case 12: pose.yaw=value;pose.pitch=std::clamp(other,-1.5f,1.5f);break;
    case 13: pose.zoom=std::clamp(value,.25f,4.f);wk.rack=other!=0;break;
    case 14: pose.pan.x=std::clamp(value,-4096.f,4096.f);pose.pan.y=std::clamp(other,-4096.f,4096.f);break;
    case 20: {
        if(value<0){browserKeyEditor.note=-1;break;}
        if(value>127)return;
        int key=int(value),a=wk.keyboardLayout().action(key);
        browserKeyEditor.choose(a<0?key:noteForAction(wk.a,a),a>=0&&a<5*slots(wk.a)?a/5:wk.bell);break;
    }
    case 21: {
        auto b=wk.book();if(!browserKeyEditor.open())return;
        browserKeyEditor.assign(b,{std::clamp(int(value),0,b.slots-1),std::clamp(int(other),0,15)},[&](int id,float v){commit(id,v);});break;
    }
    case 22: {
        auto b=wk.book();if(value<0||value>1)return;
        commit(b.base+int(value),std::clamp(int(other),0,value==0?4:2));break;
    }
    case 23: {
        if(!browserKeyEditor.open())return;
        auto b=wk.book();auto r=browserKeyEditor.selection(b);auto write=[&](int id,float v){commit(id,v);};
        if(value==0)browserKeyEditor.assign(b,{},write);
        else if(value==1)browserKeyEditor.assign(b,{-2},write);
        else if(value==2)for(int j=0;j<pm::play::Book::words;j++)write(b.base+b.start(r)+j,0);
        else if(value==3){
            browserKeyEditor.full=true;
            for(int i=8;i<16;i++){
                pm::play::Route dest{r.part,i};int start=b.start(dest);bool used=i==r.index;
                for(int j=0;j<pm::play::Book::words;j++)used|=b.data[start+j]!=0;
                for(int j=pm::play::Book::keys;j<pm::play::Book::profiles;j++){int code=int(b.data[j])-2;if(code>=0&&code%16==i&&b.type(code/16)==b.type(r.part))used=true;}
                if(used)continue;
                auto p=b.read(r);for(int j=0;j<pm::play::Fields;j++)write(b.base+start+j,p.v[j]+1);
                browserKeyEditor.assign(b,dest,write);browserKeyEditor.full=false;break;
            }
        }break;
    }
    case 24: {
        if(!browserKeyEditor.open()||value<0||value>=int(pm::play::Fields))return;
        browserKeyEditor.change(wk.book(),pm::play::Field(int(value)),int(other),[&](int id,float v){commit(id,v);});break;
    }
    case 25: {
        if(!browserKeyEditor.open()||value<0||value>3)return;
        auto b=wk.book();commit(b.base+b.start(browserKeyEditor.selection(b))+pm::play::Fields+int(value),std::clamp(other,0.f,16777215.f));break;
    }
    default:return;
    }
    values=wk.values();active=-1;preview();repaint();
}
