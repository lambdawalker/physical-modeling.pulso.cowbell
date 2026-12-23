// SPDX-License-Identifier: MIT
// Foundry supplies the parameter catalog and writes. Pulso Common owns the
// layout, hit geometry, search field and responsive control grid.
struct FoundryWorkspace : pm::ui::NativeWorkspace {
    Workshop& wk;
    explicit FoundryWorkspace(Workshop& workshop)
        :pm::ui::NativeWorkspace({650,66,470,520},{16,84,628,42},ui::stage,586,42,true),wk(workshop){
        mapRight=true;
    }

    bool workspaceVisible() const {
#ifdef PULSO_BROWSER_UI
        if(pm::ui::browser::sceneOnly)return false;
#endif
        return !wk.picking&&!wk.keyEditor.open()&&!wk.pointPad.open&&!wk.studioPanel.open&&!wk.compact;
    }

    double sceneRasterScale(double deviceScale=1)const{
        const auto scene=layout().regions[pm::ui::InstrumentLayout::Viewer];
        const double scale=std::max(double(scene.destination.w)/scene.source.w,
                                    double(scene.destination.h)/scene.source.h);
        // Round up to a quarter step to limit reallocations while dragging.
        // The cap bounds memory and software raster work on large displays.
        return std::min(2.,std::ceil(scale*deviceScale*1.4*4)/4);
    }

    void prepareDraw(bool threeD){
        coverScene=threeD;
        visible=wk.nativeWorkspaceActive=workspaceVisible();
        wk.studioPanel.launcherOverride=wk.nativeWorkspaceActive?ui::Rect{155,93,86,26}:ui::Rect{};
        wk.controlsBrowserActive=wk.nativeWorkspaceActive&&state.browsing();
        const auto scene=wk.nativeWorkspaceActive?layout().regions[pm::ui::InstrumentLayout::Viewer].source:ui::stage;
        wk.setSceneClip(scene);
    }

    void populate(){
        catalog.clear();
        const int originalPage=wk.page;
        auto addBell=[&](int id,const char* category){
            if(id<0||id>=total||meter(id)||foundry::canonical::retired(id)||!spec(id).name)return;
            const auto k=spec(id);
            const int v=discrete(id)?-1:variationFor(wk.bell,id);
            pm::ui::NativeControl c{id,v,wk.controller(id),v>=0?wk.controller(v):-1,k.name,category,{},
                wk.a[id],float(k.low),float(k.high),float(k.start),v>=0?wk.a[v]:0.f,wk.units(id)};
            c.discrete=discrete(id);
            if(c.discrete)if(auto name=wk.choiceName(id,wk.a[id]))c.choice=name;
            add(std::move(c));
        };
        for(int i=0;i<7;++i)addBell(wk.playId(i),"Play");
        constexpr const char* categories[]={"Play","Shell","Mallet","Player","Mix","Groove","Library",
                                             "Mount","Metal","Mics","Room","Arrange"};
        for(wk.page=1;wk.page<int(std::size(categories));++wk.page){
            if(wk.page==6)continue;
            for(int row=0;row<7;++row){
                const int id=wk.id(row);
                // Command-like choices remain in their dedicated pages.
                if(id==160||id==162||id==wk.base()+36)continue;
                addBell(id,categories[wk.page]);
            }
        }
        wk.page=originalPage;
        filter();
    }
    void drawWorkspace(ui::Painter& painter){
        populate();
        draw(painter,wk.input);
    }
    template<class Write>
    bool workspacePress(int x,int y,bool reverse,Write write){
        visible=workspaceVisible();
        if(!visible)return false;
        const auto [lx,ly]=point(x,y);
        if(ui::tabs.contains(lx,ly)){
            state.all=ui::tab(0,true).contains(lx,ly);
            state.search.blur();state.search.clear();state.firstRow=0;
            if(state.all)return true;
        }
        populate();
        const bool learn=wk.learn==-2;
        const bool used=press(x,y,reverse,wk.input,[&](int id,float v){if(!learn)write(id,v);},
            [&](bool all){wk.randomizeBells(all,write);});
        if(learn&&pressedControl>=0){
            wk.learn=pressedControl;wk.message="Move a MIDI controller";
            wk.input.cancel();release();
        }
        if(!used)capture(x,y);
        return used;
    }
};
