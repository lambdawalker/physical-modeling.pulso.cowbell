// SPDX-License-Identifier: MIT
// Export the current native Studio vocabulary and graph surface. HTML owns
// layout only; control IDs, preset actions and mode geometry stay in C++.
void browserStudio(bool catalog){
    namespace md=pm::model;namespace fx=pm::dsp::studio;
    auto& panel=wk.studioPanel;int base=panel.options.base;
    if(catalog){
        EM_ASM({Module.foundryStudio=({fields:{},meters:{bands:[]}});});
        for(int f=0;f<md::fields;f++){
            if(!panel.options.exposes(f)||foundry::canonical::retired(base+f))continue;
            if(!panel.options.multi&&(f==md::routing||f==md::independentOut))continue;
            auto& s=md::specs[f];
            const char* label=f==md::damper?"Auxiliary pad":f==md::pressure?"Pad pressure":s.label;
            EM_ASM({Module.foundryStudio.fields[UTF8ToString($0)]=({id:String($1),label:UTF8ToString($2),toggle:!!$3,choices:[]});},s.symbol,base+f,label,md::toggle(f));
            if(s.choices)for(int n=0;n<=s.high;n++)EM_ASM({Module.foundryStudio.fields[UTF8ToString($0)].choices.push(UTF8ToString($1));},s.symbol,s.choices[n]);
        }
        EM_ASM({Object.assign(Module.foundryStudio,{match:String($0),bypass:String($1),roomLevel:String($2),modelStart:$3,modelEnd:$4,multi:!!$5});Module.foundryStudio.meters.peak=$6;Module.foundryStudio.meters.irReady=$7;},panel.global(fx::match),panel.base+fx::bypass,panel.global(fx::impulse),base,base+md::count,panel.options.multi,base+md::peakHz,base+md::irReady);
        for(int n=0;n<md::bands;n++)EM_ASM({Module.foundryStudio.meters.bands.push($0);},base+md::fields+n);
    }
    if(!EM_ASM_INT({return !!Module.foundryStudio;}))return;
    int signature=int(panel.options.v[md::mode])+32*int(panel.membraneMode());
    if(EM_ASM_INT({return Module.foundryStudio.modeMesh?.signature!==$0;},signature)){
        EM_ASM({Module.foundryStudio.modeMesh=({signature:$0,label:$1?'Membrane · approximate mode':'Body · approximate mode',rows:[]});},signature,panel.membraneMode());
        for(int row=0;row<=18;row++){
            EM_ASM({Module.foundryStudio.modeMesh.rows.push([]);});
            for(int col=0;col<=64;col++){
                auto point=panel.modePoint(row/18.,col/64.);
                EM_ASM({Module.foundryStudio.modeMesh.rows[$0].push([$1,$2,$3]);},row,point[0],point[1],point[2]);
            }
        }
    }
    EM_ASM({Module.foundryLayout.studio=Module.foundryStudio;});
}
