// SPDX-License-Identifier: MIT
// Presentation adapters for the native recording, kit, sequencer and system
// panels. Packed state and file formats are decoded only by their native owners.
int webPanel=0,webCatalogBell=-1;
void browserWrite(int id,float value){
    if(id<0||id>=foundry::execution::end||!std::isfinite(value))return;
    if(id>=parameterCount&&id<foundry::execution::first){
        // Extended recording IDs do not index Workshop::a.
        editParameter(id,true);parameterChanged(id,value);setParameterValue(id,value);editParameter(id,false);
    }else commit(id,value);
}
void browserPanels(bool catalog){
    namespace fx=pm::dsp::studio;
    auto& p=wk.studioPanel;auto m=wk.micStrip();
    if(catalog||webCatalogBell!=wk.bell){
        webCatalogBell=wk.bell;
        EM_ASM({Module.foundryPanels=({owners:{},recording:{pages:{},fields:{}},work:{gridIds:[],chainIds:[],sections:[],strokes:[],arrange:[],meters:{bands:[],bells:[]}}});});
        // Parameter ownership is explicit; native labels use both "Bell N x"
        // and "x N" conventions, and bell 1 has no prefix for its base fields.
        auto owner=[](int id,int bell,const char* mic=""){
            EM_ASM({Module.foundryPanels.owners[$0]=({slot:$1,mic:UTF8ToString($2)});},id,bell,mic);
        };
        for(int b=0;b<maxSlots;b++){
            for(int f=0;f<stride;f++)owner(baseFor(b)+f,b,f==32||f==33?"A":"");
            for(int f=0;f<perBell;f++)owner(part(b,f),b,f==micId||f==invertId||f==delayId?"A":"");
            for(int f=0;f<gestureFields;f++)owner(gestureId(b,f),b);
            auto mic=m;mic.slot=b;
            for(int f=0;f<fx::localCount;f++)owner(p.local(mic,f),b,f<=fx::backA||f==fx::levelA||f==fx::muteA?"A":f==fx::alignTime?"A/B":"B");
        }
        auto field=[&](const char* key,int id,const char* label,const char* const* choices=nullptr,int count=0){
            if(foundry::canonical::retired(id))return;
            EM_ASM({Module.foundryPanels.recording.fields[UTF8ToString($0)]=({id:String($1),label:UTF8ToString($2),choices:[]});},key,id,label);
            for(int n=0;n<count;n++)EM_ASM({Module.foundryPanels.recording.fields[UTF8ToString($0)].choices.push(UTF8ToString($1));},key,choices[n]);
        };
        for(int i=0;i<fx::globalCount;i++){auto& f=fx::extra[i];field(f.symbol,p.global(i),i==fx::impulse?"Room level":f.name,f.choices,f.choices?int(f.hi)+1:0);}
        for(int i=0;i<fx::localCount;i++){auto& f=fx::strip[i];field(f.symbol,p.local(m,i),f.name,f.choices,f.choices?int(f.hi)+1:0);}
        field("model_a",m.model,"Mic A model",fx::models,4);field("distance_a",m.cm,"Distance A");field("angle_a",m.axis,"Angle A");
        field("polarity_a",part(wk.bell,invertId),"Invert A");field("delay_a",part(wk.bell,delayId),"Phase delay A");
        field("bypass",p.base+fx::bypass,"Bypass FX");field("custom_ir",p.options.base+pm::model::customIR,"Imported room");
        auto savedPage=p.page;bool savedB=p.secondary;
        for(int page=0;page<4;page++)for(int b=0;b<(page==1?2:1);b++){
            p.page=pm::ui::StudioPanel::Page(page);p.secondary=b;
            EM_ASM({Module.foundryPanels.recording.pages[$0+'-'+$1]=[];},page,b);
            for(int j=0;j<p.knobs();j++){auto k=p.knob(j,m);if(foundry::canonical::retired(k.id))continue;
                EM_ASM({Module.foundryPanels.recording.pages[$0+'-'+$1].push({id:String($2),label:UTF8ToString($3)});},page,b,k.id,k.label);
            }
        }
        p.page=savedPage;p.secondary=savedB;
        EM_ASM({Object.assign(Module.foundryPanels.work,{clave:String($8),tempo:String($0),transport:String($1),mode:String($2),length:String($3),stepMeter:$4,meters:{cpu:$5,peak:$6,modes:$7,bands:[],bells:[]}});},161,162,sequenceMode,chainLength,stepMeter,cpuMeter,peakMeter,modeMeter,claveId);
        for(int i:{int(claveId),int(fillId),int(sequenceMode),int(chainLength),161,162})EM_ASM({Module.foundryPanels.work.arrange.push(String($0));},i);
        for(int i=0;i<maxSlots*16;i++)EM_ASM({Module.foundryPanels.work.gridIds.push(String($0));},grid(i));
        EM_ASM({Module.foundryPanels.work.choices={};});
        for(int id:{int(claveId),int(fillId),int(sequenceMode),int(chainLength)}){
            auto s=spec(id);EM_ASM({Module.foundryPanels.work.choices[$0]=({id:String($0),label:UTF8ToString($1),choices:[]});},id,s.name);
            for(int v=int(s.low);v<=int(s.high);v++)EM_ASM({Module.foundryPanels.work.choices[$0].choices.push([$1,UTF8ToString($2)]);},id,v,studioOption(id,v));
        }
        EM_ASM({Module.foundryPanels.work.choices[$0]=({id:String($0),label:'Clock',choices:[[0,'Stopped'],[1,'Internal'],[2,'Host']]});},162);
        for(int i=0;i<8;i++)EM_ASM({Module.foundryPanels.work.chainIds.push(String($0));},chainStart+i);
        for(auto name:sectionNames)EM_ASM({Module.foundryPanels.work.sections.push(UTF8ToString($0));},name);
        for(auto name:Workshop::strokes)EM_ASM({Module.foundryPanels.work.strokes.push(UTF8ToString($0));},name);
        EM_ASM({Module.foundryPanels.recording.categories={};});
        for(int b=0;b<maxSlots;b++)for(int i=0;i<fx::localCount;i++){
            auto mic=m;mic.slot=b;EM_ASM({Module.foundryPanels.recording.categories[$0]=(['Mics','Microphones','Recording']);},p.local(mic,i));
        }
        for(int i=0;i<fx::globalCount;i++)EM_ASM({Module.foundryPanels.recording.categories[$0]=([$1?'Space Room FX Recording':'Shape FX Recording']);},p.global(i),i>=fx::syncNote&&i<=fx::impulse);
        for(int i=0;i<4;i++)EM_ASM({Module.foundryPanels.work.meters.bands.push($0);},band(wk.bell)+i);
        for(int b=0;b<maxSlots;b++)EM_ASM({Module.foundryPanels.work.meters.bells.push($0);},baseFor(b)+39);
    }
    EM_ASM({Object.assign(Module.foundryPanels.recording,{secondary:!!$0,bank:$1,section:$2,recall:$3,message:UTF8ToString($4)});Object.assign(Module.foundryPanels.work,{cell:$5,slot:$6,learn:$7,exploded:!!$8,keyHeight:$9,recording:!!$10,compact:!!$11,message:UTF8ToString($12),takeCount:$13});},p.secondary,p.bank,p.section,p.recall,p.message,wk.cell,wk.slot,wk.learn,wk.exploded,wk.keyHeight,wk.recording,wk.compact,wk.message,wk.take.size());
    if(webPanel==1){
        auto placement=p.values.place(wk.bell,p.secondary);
        double angle=(p.secondary?p.read(p.local(m,fx::angleB)):m.angle)*pm::acoustic::rad;
        if(placement.v[pm::acoustic::reverse])angle+=3.14159265358979;
        double az=placement.v[pm::acoustic::azimuth]*pm::acoustic::rad;
        EM_ASM({Module.foundryPanels.recording.polar=({enabled:!!$0,pattern:$0,points:[],capsule:[$1,$2]});},placement.type(),std::cos(placement.v[pm::acoustic::elevation]*pm::acoustic::rad)*std::sin(az),-std::cos(placement.v[pm::acoustic::elevation]*pm::acoustic::rad)*std::cos(az));
        for(int i=0;i<=96;i++){
            double t=i*6.28318530718/96,gain=pm::acoustic::polar(placement.type(),std::cos(t-angle));
            EM_ASM({Module.foundryPanels.recording.polar.points.push([$0,$1,$2]);},std::abs(gain)*std::sin(t+az),-std::abs(gain)*std::cos(t+az),gain);
        }
    }
    if(webPanel==2){
        EM_ASM({Module.foundryPanels.work.cells=[];});
        for(int i=0;i<slots(wk.a)*16;i++){auto s=Stroke::decode(int(wk.a[grid(i)]));EM_ASM({Module.foundryPanels.work.cells.push({art:$0,velocity:$1,ms:$2});},s.art,s.velocity,s.ms);}
    }
    EM_ASM({Module.foundryLayout.panels=Module.foundryPanels;});
}
bool browserPanelAction(int action,float value,float other){
    using namespace pm::ui;auto& p=wk.studioPanel;auto m=wk.micStrip();
    auto write=[&](int id,float v){browserWrite(id,v);};
    switch(action){
    case 40:{int next=std::clamp(int(value),0,1);auto& sounds=p.memory[wk.bell];if(next!=p.bank){sounds[p.bank]=p.capture(m);if(sounds[next].valid)p.apply(m,sounds[next],RecordingPreset::all,write);p.bank=next;}break;}
    case 41:p.memory[wk.bell][1-p.bank]=p.capture(m);p.message="Copied current sound";break;
    case 42:p.section=std::clamp(int(value),0,3);break;
    case 43:p.recall=std::clamp(int(value),0,2);break;
    case 44:p.message=p.capture(m).file(p.section,p.recall,true)?"Preset saved":"Unable to save preset";break;
    case 45:{RecordingPreset preset;if(preset.file(p.section,p.recall,false)){p.apply(m,preset,p.section,write);p.message="Preset loaded";}else p.message="Empty or unreadable preset";break;}
    case 46:p.secondary=value!=0;break;
    case 50:wk.selectStep(int(value),write);break;
    case 51:{auto s=Stroke::decode(int(wk.a[grid(wk.cell)]));s.art=std::clamp(int(value),0,4);if(!s.velocity)s.velocity=100;write(grid(wk.cell),s.pack());break;}
    case 52:case 53:wk.stepTarget=grid(wk.cell);write(wk.stepTarget,wk.stepValue(action==53,value));break;
    case 54:wk.copyGroove(write);break;
    case 55:if(value>=0&&value<8&&other>=0&&other<=16)write(chainStart+int(value),other);break;
    case 60:wk.slot=std::clamp(int(value),1,8);break;
    case 61:if(value>=1&&value<=6)wk.library(int(value),write);break;
    case 62:{auto bytes=wk.midiFile(value!=0);EM_ASM({Module.foundryDownload=HEAPU8.slice($0,$0+$1);},bytes.data(),bytes.size());break;}
    case 70:if(value>=0&&value<=6)wk.systemAction(int(value),write);break;
    case 71:if(wk.learn==-2&&value>=0&&value<parameterCount&&!meter(int(value))&&!foundry::canonical::retired(int(value))){wk.learn=int(value);wk.message="Move a MIDI controller";}break;
    case 72:wk.compact=false;break;
    case 73:for(int field=23;field<=29;field++)write(wk.base()+field,controls[field].start);break;
    default:return false;
    }
    return true;
}
