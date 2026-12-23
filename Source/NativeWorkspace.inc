// SPDX-License-Identifier: MIT
// Foundry supplies the parameter catalog and writes. Pulso Common owns the
// layout, hit geometry, search field and responsive control grid.
struct NativeWorkspace {
    Workshop& wk;
    Canvas canvas{Canvas::width,Canvas::height};

    explicit NativeWorkspace(Workshop& workshop):wk(workshop){}

    pm::ui::WorkspaceInteraction workspaceState;
    int catalogBell=-1;
    int browserKnob=-1;
    bool coverScene=true;

    struct NativeControl {
        int id;
        std::string terms;
    };
    std::vector<NativeControl> nativeControls;
    std::vector<int> visibleControls;

    bool workspaceVisible() const {
#ifdef PULSO_BROWSER_UI
        if(pm::ui::browser::sceneOnly)return false;
#endif
        return !wk.picking&&!wk.keyEditor.open()&&!wk.pointPad.open&&!wk.studioPanel.open&&!wk.compact;
    }

    pm::ui::InstrumentLayout workspace() const {
        constexpr ui::Rect tools{16,84,628,42};
        const bool portrait=canvas.h>canvas.w;
        return {canvas.w,canvas.h,{650,66,470,520},Canvas::height,tools,ui::stage,
                workspaceState.splitFor(portrait),workspaceState.heightFor(portrait),coverScene};
    }

    double sceneRasterScale(double deviceScale=1)const{
        const auto scene=workspace().regions[pm::ui::InstrumentLayout::Viewer];
        const double scale=std::max(double(scene.destination.w)/scene.source.w,
                                    double(scene.destination.h)/scene.source.h);
        // Round up to a quarter step to limit reallocations while dragging.
        // The cap bounds memory and software raster work on large displays.
        return std::min(2.,std::ceil(scale*deviceScale*1.4*4)/4);
    }

    void prepareDraw(bool threeD){
        coverScene=threeD;
        wk.nativeWorkspaceActive=workspaceVisible();
        wk.studioPanel.launcherOverride=wk.nativeWorkspaceActive?ui::Rect{155,93,86,26}:ui::Rect{};
        wk.controlsBrowserActive=wk.nativeWorkspaceActive&&workspaceState.browsing();
        const auto scene=wk.nativeWorkspaceActive?workspace().regions[pm::ui::InstrumentLayout::Viewer].source:ui::stage;
        wk.setSceneClip(scene);
    }

    void filterControls(){
        if(catalogBell!=wk.bell){
            catalogBell=wk.bell;
            nativeControls.clear();
            const int originalPage=wk.page;
            auto add=[&](int id,const char* category){
                if(id<0||id>=total||meter(id)||foundry::canonical::retired(id)||!spec(id).name)return;
                const auto existing=std::find_if(nativeControls.begin(),nativeControls.end(),
                    [=](const NativeControl& c){return c.id==id;});
                if(existing!=nativeControls.end()){existing->terms+=' ';existing->terms+=category;}
                else nativeControls.push_back({id,std::string(spec(id).name)+" "+category});
            };
            for(int i=0;i<7;++i)add(wk.playId(i),"Play");
            constexpr const char* categories[]={"Play","Shell","Mallet","Player","Mix","Groove","Library",
                                                 "Mount","Metal","Mics","Room","Arrange"};
            for(wk.page=1;wk.page<int(std::size(categories));++wk.page){
                if(wk.page==6)continue;
                for(int row=0;row<7;++row){
                    const int id=wk.id(row);
                    // Command-like choices remain in their dedicated pages.
                    if(id==160||id==162||id==wk.base()+36)continue;
                    add(id,categories[wk.page]);
                }
            }
            wk.page=originalPage;
        }
        visibleControls.clear();
        for(const auto& control:nativeControls)
            if(workspaceState.search.matches(control.terms))visibleControls.push_back(control.id);
    }

    pm::ui::ControlGrid controlGrid(const pm::ui::InstrumentLayout& layout) const {
        return {layout.controls,layout.controlsToolbar,int(visibleControls.size()),90};
    }

    static ui::Rect randomizeButton(ui::Rect toolbar,bool all){
        return {toolbar.x+(all?46:5),toolbar.y+5,all?44:36,30};
    }

    std::pair<int,int> editorPoint(int x,int y) {
        if(!workspaceVisible()){
            wk.setSceneClip(ui::stage);
            return {canvas.localX(x),canvas.localY(y)};
        }
        const auto layout=workspace();
        wk.setSceneClip(layout.regions[pm::ui::InstrumentLayout::Viewer].source);
        for(const auto& region:layout.regions){
            if(region.destination.contains(x,y)){
                return {region.localX(x),region.localY(y)};
            }
        }
        return {-1,-1};
    }

    bool pointSearch(int x,int y){
        const auto [localX,localY]=editorPoint(x,y);
        return workspaceState.search.point(workspaceVisible()&&
            (workspace().controls.contains(x,y)||workspace().controlsToolbar.contains(x,y)||ui::tabs.contains(localX,localY)));
    }

    bool searchKey(unsigned key,bool modified,bool findShortcut){
        if(!workspaceVisible())return false;
        if(findShortcut){
            wk.input.cancel();
            workspaceState.search.focus();
        }else if(!workspaceState.search.routeKey(key,modified,wk.input.active())){
            return false;
        }
        workspaceState.firstRow=0;
        return true;
    }

    void drawWorkspace(ui::Painter& painter,const pm::ui::InstrumentLayout& layout){
        using namespace ui;
        layout.drawDividers(painter);
        filterControls();
        auto grid=controlGrid(layout);
        workspaceState.firstRow=std::clamp(workspaceState.firstRow,0,grid.lastRow());
        grid.draw(painter,workspaceState.search,workspaceState.browsing(),workspaceState.firstRow);
        pm::ui::drawDiceButton(painter,randomizeButton(layout.controlsToolbar,false),false);
        pm::ui::drawDiceButton(painter,randomizeButton(layout.controlsToolbar,true),true);
        if(!workspaceState.browsing())return;
        if(visibleControls.empty()){
            painter.center({grid.panel.x,grid.panel.y+8,grid.panel.w,32},"No matching controls",sand);
            return;
        }
        const auto count=grid.columns()*grid.rows();
        for(int slot=0;slot<count;++slot){
            const int index=workspaceState.firstRow*grid.columns()+slot;
            if(index>=int(visibleControls.size()))break;
            const int id=visibleControls[index];
            const auto cell=grid.cell(slot);
            auto label=std::string(spec(id).name);
            while(!label.empty()&&painter.measure(label.c_str(),smallBold)>cell.w-8)label.pop_back();
            painter.center({cell.x,cell.y+2,cell.w,19},label.c_str(),paper);
            const auto control=spec(id);
            if(discrete(id)){
                std::string value=wk.choiceName(id,wk.a[id]);
                while(!value.empty()&&painter.measure(value.c_str(),smallBold)>cell.w-24)value.pop_back();
                painter.button({cell.x+8,cell.y+34,cell.w-16,30},value.c_str());
                auto cc=grid.dial(slot).cc;
                cc.y+=49;
                wk.input.badge(painter,cc,id,wk.controller(id));
            }else{
                const int variation=variationFor(wk.bell,id);
                auto dial=grid.dial(slot);
                if(variation<0){dial.ring=0;dial.value.w*=2;}
                dial.paint(painter,wk.input,id,wk.a[id],control.low,control.high,wk.units(id),wk.controller(id));
                if(variation>=0)
                    grid.dial(slot,true).paint(painter,wk.input,variation,wk.a[variation],0,100,{"%"},wk.controller(variation),teal);
            }
        }
    }

    template<class Write>
    bool workspacePress(int x,int y,bool reverse,Write write){
        pointSearch(x,y);
        if(!workspaceVisible())return false;
        auto layout=workspace();
        if(workspaceState.beginResize(layout,x,y))return true;
        auto grid=controlGrid(layout);
        if(grid.search().contains(x,y)){
            wk.input.cancel();workspaceState.search.focus();return true;
        }
        workspaceState.search.blur();
        const auto [localX,localY]=editorPoint(x,y);
        if(ui::tab(0,true).contains(localX,localY)){
            workspaceState.all=true;workspaceState.search.clear();workspaceState.firstRow=0;
            return true;
        }
        const bool all=randomizeButton(layout.controlsToolbar,true).contains(x,y);
        if(all||randomizeButton(layout.controlsToolbar,false).contains(x,y)){
            wk.input.cancel();
            wk.randomizeBells(all,write);
            return true;
        }
        if(!workspaceState.search.empty()&&grid.clear().contains(x,y)){workspaceState.search.clear();workspaceState.firstRow=0;return true;}
        if(!workspaceState.browsing()||!layout.controls.contains(x,y)){
            if(ui::tabs.contains(localX,localY)){workspaceState.all=false;workspaceState.search.clear();}
            return false;
        }

        filterControls();
        grid=controlGrid(layout);
        workspaceState.firstRow=std::clamp(workspaceState.firstRow,0,grid.lastRow());
        wk.input.cancel();
        if(grid.lastRow()&&grid.track().contains(x,y)){
            workspaceState.handle=pm::ui::WorkspaceInteraction::Handle::Scroll;
            workspaceMove(x,y);
            return true;
        }
        for(int slot=0;slot<grid.columns()*grid.rows();++slot){
            const int index=workspaceState.firstRow*grid.columns()+slot;
            if(index>=int(visibleControls.size()))break;
            if(!grid.cell(slot).contains(x,y))continue;
            const int id=visibleControls[index];
            auto dial=grid.dial(slot);
            int target=id;
            bool wantsDrag=true;
            if(discrete(id)){
                auto cc=dial.cc;
                cc.y+=49;
                if(cc.contains(x,y)){wk.input.begin(id,pm::ui::Entry::Controller);return true;}
                wantsDrag=false;
            }else{
                const int variation=variationFor(wk.bell,id);
                if(variation<0){dial.ring=0;dial.value.w*=2;}
                if(variation>=0&&grid.dial(slot,true).contains(x,y)){
                    target=variation;dial=grid.dial(slot,true);
                }else if(!dial.contains(x,y))return true;
            }
            if(wk.learn==-2){wk.learn=target;wk.message="Move a MIDI controller";return true;}
            if(!wantsDrag){
                const auto control=spec(id);
                const float next=wk.a[id]+(reverse?-1:1);
                write(id,next>control.high?control.low:next<control.low?control.high:next);
            }else if(!dial.start(wk.input,target,x,y,wk.units(target))){
                browserKnob=wk.beginTurn(target,y);
            }
            return true;
        }
        return true;
    }

    bool workspaceMove(int x,int y){
        const auto layout=workspace();
        return workspaceState.move(layout,controlGrid(layout),x,y);
    }

    bool workspaceScroll(int x,int y,double steps){
        if(!workspaceVisible()||!workspaceState.browsing()||!steps)return false;
        auto layout=workspace();
        if(!layout.controls.contains(x,y))return false;
        const auto grid=controlGrid(layout);
        if(browserKnob<0&&!wk.input.active())
            workspaceState.scroll(grid,steps);
        return true;
    }
};
