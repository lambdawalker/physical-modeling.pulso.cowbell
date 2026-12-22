// Exercise the real portable editor without an audio device or a display.
#include "voice.inc"
#include <array>
#include <cassert>
#include <cstring>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "Art.hpp"
struct MidiDrag { void start(const char*){} };
#include "Panel.hpp"
#include "font.inc"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
using namespace foundry;
#include "SoftwareCanvas.hpp"
#include "vendor/pulso/common/include/pm/ui/instrument_layout.hpp"

int main(){
    SoftwareCanvas display;
    {
        Workshop editor;
        Pose camera;
        auto write=[&](int i,float v){if(i>=execution::first)editor.executionData.set(i,v);else editor.a[i]=v;};
        editor.rack=false;editor.keyEditor.choose(60,0);auto book=editor.book();
        display.paint({1120,800},editor,camera,-1,true);
        auto& e=editor.keyEditor;assert(!e.previewPixels.empty());
        auto velocity=execution::Editor::knob(execution::Velocity);assert(e.scroll(velocity.cx(),velocity.cy(),1,true,true,book));assert(e.draft.recipe[execution::VelocityVar]==1);e.draft.edit(execution::VelocityVar,0);
        auto before=book.recipe(0);assert(e.down(150,350,false,editor.input,book,write));
        assert(e.move(190,375,book,write));e.drag=-1;
        assert(e.draft.recipe[execution::X]!=before[execution::X]);assert(book.recipe(0)[execution::X]==before[execution::X]);
        assert(e.down(190,375,true,editor.input,book,write)&&e.audition);e.audition=false;
        assert(e.down(e.done.cx(),e.done.cy(),false,editor.input,book,write)&&!e.open());
        assert(book.edited(0)&&book.recipe(0)[execution::X]!=before[execution::X]);
        e.choose(60,0);display.paint({1344,960},editor,camera,-1,true);assert(!e.previewPixels.empty());
        const auto point=e.draft.recipe[execution::X];
        {pm::ui::DialModifiers shift(true);e.down(150,350,false,editor.input,book,write);e.move(170,330,book,write);e.drag=-1;}
        assert(e.draft.recipe[execution::X]==point&&e.draft.recipe[execution::XVar]>before[execution::XVar]);
        const int anchorX=e.draft.recipe[execution::X];e.surfaceShape=true;
        for(int face=0;face<3;face++)for(double y:{0.,.25,.75,1.})for(double x:{0.,.25,.5,1.}){
            const double shown=execution::SurfaceMap::project(face,x,y,true);
            assert(std::abs(execution::SurfaceMap::inverse(face,shown,y,true)-x)<1e-6);
        }
        display.paint({1120,800},editor,camera,-1,true);const auto revision=e.sceneRevision;const auto previous=e.cameraYaw;
        e.down(e.viewport.cx(),e.viewport.cy(),false,editor.input,book,write,false,2);e.move(e.viewport.cx()+24,e.viewport.cy()+12,book,write);e.drag=-1;
        display.paint({1120,800},editor,camera,-1,true);assert(e.cameraYaw!=previous&&e.sceneRevision>revision&&e.draft.recipe[execution::X]==anchorX);
        auto savedRecipe=book.recipe(e.draft.profile);int hit=-1;for(int i=0;i<int(e.previewContacts.size());i++)if(e.previewContacts[i].face){hit=i;break;}assert(hit>=0);
        e.audition=false;e.down(e.viewport.x+hit%e.viewport.w,e.viewport.y+hit/e.viewport.w,false,editor.input,book,write);assert(e.audition);assert(e.draft.recipe[execution::X]==e.previewContacts[hit].x&&e.draft.recipe[execution::Y]==e.previewContacts[hit].y);auto savedAfter=book.recipe(e.draft.profile);assert(std::equal(std::begin(savedAfter.v),std::end(savedAfter.v),std::begin(savedRecipe.v)));e.drag=-1;e.audition=false;
        assert(!e.pickPreview(-1,0)&&!e.audition);
        const auto zoom=e.cameraZoom;e.scroll(e.viewport.cx(),e.viewport.cy(),1,false,false,book);assert(e.cameraZoom>zoom);
        e.down(e.viewport.x+hit%e.viewport.w,e.viewport.y+hit/e.viewport.w,true,editor.input,book,write);assert(e.audition);e.audition=false;
        e.type(27,editor.input,book,write);assert(e.open());e.type(27,editor.input,book,write);assert(!e.open());
    }
    Workshop w;
    Pose p;
    // Fresh/reset framing includes every capsule across the default rack at
    // its physical distance; subsequent user camera changes remain explicit.
    w.scene(p);Mesh fresh;fresh.build(p);bool capsule=false;
    for(std::size_t i=0;i<fresh.triangles.size();++i)if(fresh.articulation(i)>=100){
        capsule=true;assert(std::abs(fresh.triangles[i].x)<ui::stage.w*.5f-8);
    }
    assert(capsule);
    for(Canvas size:{Canvas{840,600},Canvas{1344,960},Canvas{1491,923}}){
        w.page=0;
        display.paint(size,w,p,-1,true);
        assert(display.screen.w+size.x()*2<=size.w);
        assert(display.screen.h+size.y()*2<=size.h);
        auto color=[&](int x,int y){return display.screen[display.pixel(y)][display.pixel(x)];};
        assert(color(ui::tab(0).x+10,ui::tab(0).cy())==foundryNativeColor(ui::teal));
        auto piano=w.keyboardLayout();
        assert(piano.limit>0);
        for(int j:{54,55,60,74}){
            auto k=piano.keys[j].rect;
            int x=size.localX(size.x()+display.pixel(k.cx()));
            int y=size.localY(size.y()+display.pixel(k.y+k.h-8));
            assert(w.pianoAt(x,y)==piano.action(j));
        }
        for(int j=0;j<7;j++){
            auto knob=ui::playDial(j).knob;
            int x=knob.cx(),y=knob.cy();
            bool amber=false;
            for(int u=knob.x;u<knob.x+knob.w;++u)
                for(int v=knob.y;v<knob.y+knob.h;++v)amber|=color(u,v)==foundryNativeColor(ui::amber);
            assert(amber);
            int px=size.x()+display.pixel(x),py=size.y()+display.pixel(y);
            assert(w.at(size.localX(px),size.localY(py))==w.playId(j));
        }
        for(int b=0;b<slots(w.a);b++){
            auto& hit=display.picks.data;
            assert(std::find(hit.begin(),hit.end(),5*b)!=hit.end());
            assert(std::find(hit.begin(),hit.end(),5*b+2)!=hit.end());
            assert(std::find(hit.begin(),hit.end(),100+b)!=hit.end());
        }
    }
    // Scrolling changes which parameters are under the same visible knobs.
    const auto topKnob=ui::playDial(0).knob;
    const auto bottomKnob=ui::playDial(7).knob;
    assert(!w.scrollControls(ui::stage.cx(),ui::stage.cy(),-1));
    assert(w.scrollControls(topKnob.cx(),topKnob.cy(),-1));
    assert(w.at(topKnob.cx(),topKnob.cy())==w.playId(2));
    assert(w.at(bottomKnob.cx(),bottomKnob.cy())==w.base()+22);
    assert(w.scrollControls(topKnob.cx(),topKnob.cy(),-1));
    assert(w.at(bottomKnob.cx(),bottomKnob.cy())==w.base()+26);
    const auto movedVelocity=ui::playDial(3).knob;
    assert(w.stageControl(p,movedVelocity.cx(),movedVelocity.cy()));
    assert(w.strikes.move(movedVelocity.cy()-160));
    assert(w.strikes.targets[w.bell].velocity==127);
    w.strikes.drag=-1;
    assert(w.scrollControls(topKnob.cx(),topKnob.cy(),1));
    assert(w.scrollControls(topKnob.cx(),topKnob.cy(),1));
    assert(w.at(topKnob.cx(),topKnob.cy())==w.playId(0));

    // Focus each area and round-trip a scaled screen pixel through the
    // same picker used by SDL, Cairo and the portable plug-in editor.
    for(auto button:{ui::frontView,ui::bendView,ui::sideView}){
        auto f=button.y==ui::frontView.y?Areas::front:button.y==ui::bendView.y?Areas::bend:Areas::side;
        assert(w.stageControl(p,button.cx(),button.cy())&&!w.rack);
        auto knob=pm::ui::auditionDial().knob;
        assert(w.stageControl(p,knob.cx(),knob.cy()));
        assert(w.strikes.move(knob.cy()-160)&&w.strikes.targets[0].velocity==127);
        w.strikes.drag=-1;
        for(Canvas size:{Canvas{840,600},Canvas{1491,923}}){
            display.paint(size,w,p,-1,true);
            Mesh mesh;mesh.prepare(p,true);
            auto v=Wall(0,p,f).at(mesh.triangles,.5f,.5f);
            int x=size.localX(size.x()+display.pixel(ui::stage.cx()+v.x));
            int y=size.localY(size.y()+display.pixel(ui::stage.cy()-v.y));
            assert(w.aim(p,x,y,true)&&w.pointer.point.face==f);
            auto hit=w.tap(w.pointer,true);
            assert(hit.action==1&&hit.velocity==127&&std::abs(hit.point.y-64)<4);
            w.contacts[0]=hit.point;
            display.paint(size,w,p,1,true);
            assert(display.mesh.marks==1&&p.target==hit.point&&p.hovered==f);
            assert(!w.pick(p,5,5).point.face);
            auto& target=w.strikes.targets[0];
            target.set(0,8);
            display.paint(size,w,p,1,true);
            assert(display.mesh.marks==2&&p.target==hit.point&&p.preview.x==8);
            auto repeat=w.strikes.hit(0,true);
            assert(repeat.point==p.preview&&repeat.velocity==127);
            display.paint(size,w,p,1,true);
            assert(display.mesh.marks==1&&!p.preview.face);
        }
    }
    // A point on the fitted model still maps to the same physical surface
    // when the viewer covers a tall or wide host panel.
    assert(w.stageControl(p,ui::frontView.cx(),ui::frontView.cy()));
    p.pan={16.f,-8.f};
    for(auto destination:{ui::Rect{24,110,628,175},ui::Rect{24,84,300,510}}){
        const auto region=pm::ui::InstrumentRegion::cover(ui::stage,destination);
        w.setSceneClip(region.source);
        const auto fitted=w.renderPose(p);
        Mesh mesh;mesh.prepare(fitted,true);
        auto v=Wall(0,fitted,Areas::front).at(mesh.triangles,.5f,.5f);
        const int px=destination.x+int((ui::stage.cx()+v.x-region.source.x)*destination.w/region.source.w);
        const int py=destination.y+int((ui::stage.cy()-v.y-region.source.y)*destination.h/region.source.h);
        assert(destination.contains(px,py));
        auto pick=w.pick(p,region.localX(px),region.localY(py));
        assert(pick.point.face==Areas::front&&std::abs(pick.point.y-64)<7);
    }
    w.setSceneClip(ui::stage);
    SoftwareCanvas::Buffer<uint32_t> sample,filtered;
    sample.resize(4,4);
    sample[1][1]=0;sample[1][2]=0xffffff;
    sample[2][1]=0xffffff;sample[2][2]=0;
    SoftwareCanvas::resample(sample,{1,1,2,2},filtered,1,1);
    assert(filtered[0][0]==0x7f7f7f||filtered[0][0]==0x808080);
    w.rack=true;w.pointer={};p.resetView();
    w.a[slotsId]=maxSlots;w.bell=maxSlots-1;w.clampSelection();
    for(w.page=0;w.page<17;w.page++)display.paint({1120,800},w,p,-1,false);
    w.page=0;
    w.announce(w.bell*5);
    display.paint({1120,800},w,p,0,true);
    assert(display.under.w==ui::caption.w);
    w.picking=true;
    display.paint({1120,800},w,p,-1,true);
    assert(!w.fading);
}
