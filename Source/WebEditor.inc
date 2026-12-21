// SPDX-License-Identifier: MIT
// Browser presentation adapter. Native parameter IDs, profiles and audition
// targets remain owned by Foundry; no DSP or saved-state format is duplicated.
#include "surface-map.hpp"
#include "StudioWeb.inc"
#include "BrowserPanels.inc"

void browserLayout(bool catalog) override {
    EM_ASM({Module.foundryLayout=({bell:$0,count:$1,max:$2,profile:$3,gesture:$4,grip:$5,shape:$6,xDepth:$7,yDepth:$8,velocityDepth:$9,parameterCount:$10,groups:{},slots:[]});},
        wk.bell,slots(wk.a),maxSlots,int(wk.values()[6]),gestureId(wk.bell),wk.base()+8,shapeId(wk.bell),
        Depths::id(TargetX,wk.bell),Depths::id(TargetY,wk.bell),Depths::id(Velocity,wk.bell),parameterCount);
    const auto& target=wk.strikes.targets[wk.bell];
    EM_ASM({Object.assign(Module.foundryLayout,{x:$0,y:$1,velocity:$2,face:$3,rack:!!$4,vibration:!!$5,view:$6});},
        target.point.x,target.point.y,target.velocity,target.point.face,wk.rack,pose.vibrate,wk.view);
    EM_ASM({Object.assign(Module.foundryLayout,{spreadX:$0,spreadY:$1,rotation:$2,variationShape:$3});},target.spreadX,target.spreadY,target.rotation,target.variationShape);
    EM_ASM({Module.foundryLayout.surfaceMap=({rows:[],spans:[]});});
    for(int row=0;row<7;row++)EM_ASM({Module.foundryLayout.surfaceMap.rows.push($0);Module.foundryLayout.surfaceMap.spans.push($1);},foundry::execution::SurfaceMap::height[row],foundry::execution::SurfaceMap::rowWidth(target.point.face==foundry::Areas::bend?1:target.point.face==foundry::Areas::side?2:0,row));
    EM_ASM({Module.foundryLayout.surfaces=[];});
    for(int face=0;face<3;face++){
        pm::execution::Surface chart{pm::execution::SurfaceShape::trapezoid};
        for(int row=0;row<7;row++)chart.rows.push_back({foundry::execution::SurfaceMap::height[row],foundry::execution::SurfaceMap::rowWidth(face,row)});
        pm::ui::browser::surface(chart);
        const char* labels[]={"Front","Bend","Side"};const int ids[]={1,3,2};
        EM_ASM({Module.foundryLayout.surfaces.push(Object.assign({id:$0,label:UTF8ToString($1)},Module.pulsoSurface));},ids[face],labels[face]);
    }
    EM_ASM({Module.foundryLayout.camera=({yaw:$0,pitch:$1,zoom:$2,x:$3,y:$4,rack:!!$5});},pose.yaw,pose.pitch,pose.zoom,pose.pan.x,pose.pan.y,wk.rack);
    if(wk.keyEditor.open()){
        auto b=wk.book();wk.keyEditor.ensure(b);auto& d=wk.keyEditor.draft;
        EM_ASM({Module.foundryLayout.key=({note:$0,part:$1,profile:$2,layout:$3,revision:$4,error:UTF8ToString($5),profiles:[],layouts:[],bindings:[],specs:[]});},d.note,d.part,d.profile,d.layout,d.revision,d.error.c_str());
        foundry::Pose profilePose;wk.shape(profilePose,d.part);wk.keyEditor.preparePreview(profilePose,b);
        auto& pe=wk.keyEditor;
        EM_ASM({
            if(!Module.profileScene||Module.profileScene.revision!==$0){
                Module.profileScene=({revision:$0,width:$3,height:$4,count:$2,data:HEAPU8.slice($1,$1+$2*16).buffer});
            }
            Module.foundryLayout.key.scene=Module.profileScene;
            Module.profileScene.fitWidth=$10;Module.profileScene.fitHeight=$11;
            Module.profileScene.camera=({yaw:$5,pitch:$6,zoom:$7,x:$8,y:$9});
            Module.profileScene.map=({rows:[],spans:[]});
        },pe.sceneRevision,pe.previewVertices.data(),pe.previewVertices.size(),pe.viewport.w,pe.viewport.h,pe.cameraYaw,pe.cameraPitch,pe.cameraZoom,pe.cameraX,pe.cameraY,pe.fitWidth,pe.fitHeight);
        EM_ASM({Module.profileScene.pickSerial=$0;Module.profileScene.point=({face:$1,x:$2,y:$3});},pe.pickSerial,d.recipe[foundry::execution::Face],d.recipe[foundry::execution::X],d.recipe[foundry::execution::Y]);
        for(int row=0;row<7;row++)EM_ASM({Module.profileScene.map.rows.push($0);Module.profileScene.map.spans.push($1);},foundry::execution::SurfaceMap::height[row],foundry::execution::SurfaceMap::rowWidth(d.recipe[foundry::execution::Face],row));
        for(int f=0;f<foundry::execution::Fields;f++){auto s=foundry::execution::specs[f];EM_ASM({Module.foundryLayout.key.specs.push({key:UTF8ToString($0),max:$1,min:$2,name:UTF8ToString($3),unit:UTF8ToString($4),group:UTF8ToString($5),choices:[]});},s.key,s.high,s.low,s.label,s.unit,foundry::execution::category(f));}
        for(int f=0;f<foundry::execution::Fields;f++)for(int v=0;v<=foundry::execution::specs[f].high;v++)if(auto label=foundry::execution::Recipe::choice(f,v))EM_ASM({Module.foundryLayout.key.specs[$0].choices.push(UTF8ToString($1));},f,label);
        for(int p=0;p<16;p++){char name[25];b.name({d.part,p},name);auto q=b.recipe(p);
            EM_ASM({Module.foundryLayout.key.profiles.push({id:$0,name:UTF8ToString($1),values:[]});},p,name);
            for(int f=0;f<foundry::execution::Fields;f++)EM_ASM({Module.foundryLayout.key.profiles[$0].values.push($1);},p,q[f]);
        }
        for(int l=0;l<13;l++)if(b.layoutUsed(l)){char name[25];b.layoutName(l,name);EM_ASM({Module.foundryLayout.key.layouts.push({id:$0,name:UTF8ToString($1)});},l,name);
            for(int n=0;n<128;n++){auto r=b.routeAt(l,n);if(r.assigned())EM_ASM({Module.foundryLayout.key.bindings.push({layout:$0,note:$1,bell:$2,profile:$3});},l,n,r.part+1,r.index);}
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
        for(int row=0;row<7;++row){int id=page?wk.id(row):wk.playId(row);if(foundry::canonical::retired(id))continue;
            EM_ASM({(Module.foundryLayout.groups[$0]||(Module.foundryLayout.groups[$0]=[])).push(String($1));},page,id);
        }
    }
    wk.page=saved;
    EM_ASM({Module.foundryLayout.groups[10]=([$0,$1,$2,$3]).map(String);},parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::space),parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::early),parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::impulse),foundry::execution::first-pm::model::count+pm::model::customIR);
    for(int field=pm::model::hands;field<=pm::model::rightTouch;field++)EM_ASM({Module.foundryLayout.groups[3].push(String($0));},foundry::execution::first-pm::model::count+field);
    if(catalog){
        EM_ASM({Module.foundryLayout.categoryIds={};Module.foundryLayout.retired=[];Module.foundryLayout.malletPresets={};});
        for(int id=0;id<foundry::execution::first;id++)if(foundry::canonical::retired(id))EM_ASM({Module.foundryLayout.retired.push(String($0));},id);
        for(int b=0;b<maxSlots;b++)for(int preset=0;preset<4;preset++)EM_ASM({const map=Module.foundryLayout.malletPresets;map[$0]||=({target:String($1),values:[]});map[$0].values.push($2);},baseFor(b)+18,baseFor(b)+2,foundry::canonical::malletHardness[preset]);
        int bell=wk.bell;
        for(wk.bell=0;wk.bell<int(maxSlots);wk.bell++)for(int page=0;page<=16;page++){
            if(page==6||page==12||page==13)continue;
            wk.page=page;
            for(int row=0;row<7;row++){int id=page?wk.id(row):wk.playId(row);if(foundry::canonical::retired(id))continue;
                EM_ASM({(Module.foundryLayout.categoryIds[$0]||(Module.foundryLayout.categoryIds[$0]=[])).push(String($1));},page,id);
            }

        }
        wk.bell=bell;wk.page=saved;
        EM_ASM({for(const page of ([3,10]))Module.foundryLayout.categoryIds[page]=[...new Set([...(Module.foundryLayout.categoryIds[page]||[]),...Module.foundryLayout.groups[page]])];});
    }
    browserStudio(catalog);
    browserPanels(catalog);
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
    case 15: wk.strikes.targets[wk.bell].set(3,value);wk.strikes.targets[wk.bell].set(4,other);break;
    case 16: wk.strikes.targets[wk.bell].set(5,value);break;
    case 17: wk.strikes.targets[wk.bell].set(6,value);break;
    case 20: {
        if(value<0){wk.keyEditor.note=wk.keyEditor.draft.note=-1;break;}
        if(value>127)return;int key=int(value),a=wk.keyboardLayout().action(key);
        wk.keyEditor.choose(a<0?key:noteForAction(wk.a,a),a>=0&&a<5*slots(wk.a)?a/5:wk.bell);wk.keyEditor.ensure(wk.book());break;
    }
    case 21: {if(!wk.keyEditor.open())return;auto& d=wk.keyEditor.draft;d.part=std::clamp(int(value),0,slots(wk.a)-1);d.select(wk.book(),int(other));break;}
    case 22: {if(!wk.keyEditor.open()||value<0||value>12||!wk.book().layoutUsed(int(value)))return;wk.keyEditor.draft.layout=int(value);break;}
    case 24: {if(!wk.keyEditor.open()||value<0||value>=int(foundry::execution::Fields))return;wk.keyEditor.draft.edit(int(value),other);break;}
    case 26: {auto& d=wk.keyEditor.draft;d.createProfile=value!=0;d.createLayout=other!=0;if(d.createProfile)d.profileName.clear();if(d.createLayout)d.layoutName.clear();break;}
    case 27: case 28: { // Packed printable characters, eight words per name.
        if(!wk.keyEditor.open()||value<0||value>=8||other<0||other>16777215)return;
        auto& name=action==27?wk.keyEditor.draft.profileName:wk.keyEditor.draft.layoutName;
        if(value==0)name.clear();unsigned word=unsigned(other);for(int j=0;j<3;j++,word>>=8)if((word&255)>=32&&(word&255)<127)name+=char(word&255);break;
    }
    case 29: {
        if(!wk.keyEditor.open())return;
        if(wk.keyEditor.draft.save(wk.book(),[&](int id,float v){commit(id,v);}))wk.keyEditor.note=wk.keyEditor.draft.note=-1;
        break;
    }
    case 30: {if(wk.keyEditor.open())auditionExecution();break;}
    case 31: {if(!wk.keyEditor.open())return;auto& e=wk.keyEditor;e.cameraYaw=value;e.cameraPitch=std::clamp(other,-1.45f,1.45f);e.invalidateCamera();break;}
    case 32: {if(!wk.keyEditor.open())return;auto& e=wk.keyEditor;e.cameraZoom=std::clamp(value,.25f,4.f);e.cameraX=std::clamp(other,-4096.f,4096.f);e.invalidateCamera();break;}
    case 33: {if(!wk.keyEditor.open())return;auto& e=wk.keyEditor;e.cameraY=std::clamp(value,-4096.f,4096.f);e.invalidateCamera();break;}
    case 34: {if(!wk.keyEditor.open())return;wk.keyEditor.resetCamera();break;}
    case 35: {if(!wk.keyEditor.open())return;break;}
    case 37: {if(!wk.keyEditor.open()||!std::isfinite(value)||!std::isfinite(other))return;auto& e=wk.keyEditor;foundry::Pose pose;wk.shape(pose,e.draft.part);e.preparePreview(pose,wk.book());if(e.pickPreview(int(std::clamp(value,-1.f,4096.f)),int(std::clamp(other,-1.f,4096.f)))){e.audition=false;auditionExecution();}break;}
    case 90:webPanel=std::clamp(int(value),0,2);return; // HTML visibility does not alter the 3D scene.
    case 36: {wk.studioPanel.recordingPreset(wk.micStrip(),int(value),[&](int id,float v){browserWrite(id,v);});break;}

    default:if(!browserPanelAction(action,value,other))return;
    }
    values=wk.values();active=-1;preview();repaint();
}
