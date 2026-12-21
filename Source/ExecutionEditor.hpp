// SPDX-License-Identifier: MIT
#pragma once
#include "ExecutionProfile.hpp"
#include "ExecutionSurface.hpp"
#include "Art.hpp"
#include "vendor/pulso/common/include/pm/ui/key_editor.hpp"

namespace foundry::execution {
// The same draft and save transaction is used by the native and HTML adapters.
struct Editor:pm::ui::KeyEditor {
 mutable Draft draft;
 bool audition=false,confirmClose=false,surfaceShape=false;
 float cameraYaw=.22f,cameraPitch=-.12f,cameraZoom=1,cameraX=0,cameraY=0;int cameraMode=0,sceneRevision=0,cameraNote=-1;
 std::vector<foundry::Vertex> previewVertices;float fitWidth=310,fitHeight=184;
 static constexpr pm::ui::Rect chart{42,289,258,184},viewport{442,289,310,184};
 void invalidateCamera(){previewRevision=-1;sceneRevision++;}
 void resetCamera(){cameraYaw=draft.recipe[Face]==2?1.5707963f:draft.recipe[Face]==1?.785398f:.22f;cameraPitch=-.12f;cameraZoom=1;cameraX=cameraY=0;invalidateCamera();}
 int dragField=-1,originX=0,originY=0;double originValue=0,originVariation=0;
 unsigned pickSerial=0;
 std::vector<foundry::Contact> previewContacts;
 int nameEditing=-1,affectedOffset=0;bool showAffected=false;
 std::vector<unsigned> previewPixels;std::vector<float> previewDepth;int previewRevision=-1;
 static constexpr pm::ui::Rect window{16,72,1088,708},map{42,267,258,214},done{950,738,130,30},cancel{852,738,86,30};
 static constexpr int entryTag=31000;
 static constexpr pm::ui::Rect choice(int i){return {42+i*336,130,278,34};}
 static constexpr pm::ui::Rect modeToggle(int i){auto r=choice(i);return {r.x+r.w+6,r.y,34,34};}
 static constexpr pm::ui::Rect gripSwitch{290,514,32,18};
 static constexpr pm::ui::Rect mapTool(int i){return {42+i*45,226,40,30};}
 static constexpr pm::ui::Rect selectBox(int field){
  if(field==ReleaseCurve)return {842,610,208,27};if(field==CloseCurve)return {842,555,208,27};if(field==VelocitySource)return {860,229,70,22};return {};
 }
 inline static constexpr int editable[]={X,Y,AreaAngle,foundry::execution::Velocity,ContactPoint,Angle,MotionSpeed,MotionDirection,FollowThrough,WithdrawDelay,WithdrawAcceleration,Grip,CloseDelay,CloseTime,ReleaseDelay,Release,GripRemaining,GripX,GripY,GripArea};
 static constexpr pm::ui::Rect knob(int f){
  if(f==X)return {314,289,110,64};if(f==Y)return {314,359,110,64};if(f==AreaAngle)return {314,429,110,64};
  constexpr int strikes[]={foundry::execution::Velocity,ContactPoint,Angle,MotionSpeed,MotionDirection,FollowThrough,WithdrawDelay,WithdrawAcceleration};
  constexpr int grips[]={Grip,CloseDelay,CloseTime,ReleaseDelay,Release,GripRemaining,GripX,GripY,GripArea};
  for(int i=0;i<8;i++)if(f==strikes[i])return {786+(i%3)*100,260+(i/3)*76,98,74};
  for(int i=0;i<9;i++)if(f==grips[i])return {38+(i%5)*154,544+(i/5)*83,148,80};
  return {};
 }
 void ensure(Book b)const{if(open()&&draft.note!=note)draft.load(b,note,preferred);}
 pm::play::Route selection(Book b)const{ensure(b);return {draft.part,draft.profile};}
 void choose(int n,int d){pm::ui::KeyEditor::choose(n,d);draft.note=-1;confirmClose=false;nameEditing=-1;showAffected=false;cameraNote=-1;}
 pm::play::Profile point(Book b)const{ensure(b);auto p=b.read({draft.part,draft.profile});auto& q=draft.recipe;
  p.v[pm::play::X]=q[X];p.v[pm::play::Y]=q[Y];p.v[pm::play::SpreadX]=std::lround(q[XVar]*1.27);p.v[pm::play::SpreadY]=std::lround(q[YVar]*1.27);p.v[pm::play::Rotation]=q[AreaAngle];p.v[pm::play::Shape]=q[Shape];p.v[pm::play::Face]=q[Face];return p;
 }
 template<class Build>void project(pm::ui::theme::Brush&,pm::ui::Rect,Book b,Build){ensure(b);guide.clear();}
 void legend(pm::ui::theme::Brush&,Book,int)const{}
 static pm::ui::Dial dial(int f,bool outer=false){auto r=knob(f);bool paired=specs[f].variation>=0;int side=40;
  return {{r.cx()-side/2,r.y+18,side,side},{r.x+(outer?r.w/2:0),r.y+r.h-17,paired?r.w/2:r.w,18},{},paired?(outer?2:1):0};}
 bool visible(int f)const{return !Recipe::retired(f)&&(!draft.recipe[Action]||std::string(category(f))=="grip");}

 void paint(pm::ui::theme::Brush& g,const pm::ui::Entry& input,Book b){
  using namespace pm::ui;using namespace theme;ensure(b);auto& q=draft.recipe;char text[150],name[25];
  g.frame(window,backgroundColor,10);g.text(42,102,"Execution profile",paper,title);
  std::snprintf(text,sizeof text,"MIDI %d",note);g.text(235,102,text,teal,mono);g.button({1050,82,30,26},"X");
  g.frame({30,112,1060,104},surface,8);
  const char* labels[]={"Keyboard layout","Execution profile","Bell"};
  for(int i=0;i<3;i++){auto cell=choice(i);g.text(cell.x,124,labels[i],sand,smallBold);g.frame(cell,well,5);
   if(i==0){b.layoutName(draft.layout,name);g.center(cell,draft.createLayout?draft.layoutName.c_str():name,paper);}
   else if(i==1){b.name({draft.part,draft.profile},name);g.center(cell,draft.createProfile?draft.profileName.c_str():name,paper);}
   else{std::snprintf(text,sizeof text,"Bell %d",draft.part+1);g.center(cell,text,paper);}
   if(i<2)g.button(modeToggle(i),i==0?(draft.createLayout?"+":"Edit"):(draft.createProfile?"+":"Edit"),i==0?draft.createLayout:draft.createProfile);
  }
  g.button({42,174,83,28},"Strike",!q[Action]);g.button({130,174,83,28},"Choke",q[Action]);
  int affected=0;draft.affected(b,[&](int,int,int,bool){affected++;});std::snprintf(text,sizeof text,"%d %s use these settings",affected,affected==1?"key will":"keys will");g.text(378,191,text,paper);
  int shown=0;draft.affected(b,[&](int l,int n,int p,bool current){if(shown++>=4)return;b.layoutName(std::min(l,12),name);std::snprintf(text,sizeof text,"%s %d/B%d",l==13?"New":name,n,p+1);g.text(378+(shown-1)*139,207,text,current?teal:muted,tiny);});
  g.button({966,172,108,27},"Affected keys",showAffected);
  if(!q[Action]){
   g.frame({30,218,736,280},surface);g.text(42,242,"Strike position",paper,title);
   constexpr const char* tools[]={"S1","S2","S3","( )","[ ]","Hit","Shape"};
   for(int i=0;i<7;i++){auto r=mapTool(i);r.y=251;r.w=39;g.button(r,i==6?"":tools[i],i<3?q[Face]==i:i<5?q[Shape]==i-3:i==6&&surfaceShape);
    if(i==6){auto color=surfaceShape?ink:teal;g.line(r.x+14,r.y+6,r.x+25,r.y+6,color,2);g.line(r.x+25,r.y+6,r.x+32,r.y+24,color,2);g.line(r.x+32,r.y+24,r.x+7,r.y+24,color,2);g.line(r.x+7,r.y+24,r.x+14,r.y+6,color,2);g.line(r.cx(),r.y+9,r.cx(),r.y+21,color);}}

   auto project=[&](double x,double y){return std::pair{chart.x+int(chart.w*SurfaceMap::project(q[Face],std::clamp(x,0.,1.),std::clamp(y,0.,1.),surfaceShape)),chart.y+int(chart.h*(1-std::clamp(y,0.,1.)))};};
   if(!surfaceShape)g.frame(chart,well,6);else for(int row=0;row<chart.h;row++){double y=1-row/double(chart.h);auto a=project(0,y),b=project(1,y);g.line(a.first,a.second,b.first,b.second,well);}
   for(int i=0;i<=4;i++){double y=i/4.;auto a=project(0,y),b=project(1,y);g.line(a.first,a.second,b.first,b.second,edge);}
   for(int j=0;j<=4;j++)for(int i=0;i<6;i++){auto a=project(j/4.,SurfaceMap::height[i]),b=project(j/4.,SurfaceMap::height[i+1]);g.line(a.first,a.second,b.first,b.second,edge);}
   auto anchor=project(q[X]/127.,q[Y]/127.);double a=q[AreaAngle]*.01745329252;
   int px=0,py=0;for(int i=0;i<=64;i++){double t=i*6.283185307/64,u=std::cos(t),v=std::sin(t);if(q[Shape]){double d=std::max(std::abs(u),std::abs(v));u/=d;v/=d;}
    double dx=u*q[XVar]/100.,dy=v*q[YVar]/100.;auto p=project(q[X]/127.+dx*std::cos(a)-dy*std::sin(a),q[Y]/127.+dx*std::sin(a)+dy*std::cos(a));
    if(i&&i%2)g.line(px,py,p.first,p.second,teal,2);px=p.first;py=p.second;}
   g.arc(anchor.first,anchor.second,7,0,6.2831853,amber,3);g.text(42,488,"Drag: aim / Shift: variation / Right-click: strike",muted,tiny);
   for(int i=0;i<5;i++){const char* labels[]={"Orbit","Pan","-","+","Reset"};g.button({442+i*62,251,59,28},labels[i],i<2&&cameraMode==i);}
   g.frame({778,218,312,280},surface);g.text(792,242,"Strike",paper,title);

   g.button({936,229,140,22},"Withdraw mallet",q[WithdrawOn]);
   g.button(selectBox(VelocitySource),Recipe::choice(VelocitySource,q[VelocitySource]),false);
  }else{g.frame({30,218,1060,280},surface);g.center({30,290,1060,40},"Choke closes the hand on the ringing bell. No new strike.",paper,title);g.button({492,360,136,34},"Preview choke");}
   g.frame({30,504,1060,226},surface);g.text(42,530,"Grip controls",paper,title);g.text(205,530,"Release",paper,title);
   g.fill(gripSwitch,q[ReleaseOn]?teal:edge,9);g.fill({gripSwitch.x+(q[ReleaseOn]?16:2),gripSwitch.y+2,14,14},q[ReleaseOn]?ink:muted,7);
   g.text(350,530,"Close hand",paper,title);g.fill({470,514,32,18},q[CloseOn]?teal:edge,9);g.fill({q[CloseOn]?486:472,516,14,14},q[CloseOn]?ink:muted,7);g.right(1072,530,"Bell-hand contact",muted);
   for(int f:editable)if(visible(f)){
    auto r=knob(f);const char* labelText=specs[f].label;
    if(f==ContactPoint){g.center({r.x,r.y-5,r.w,14},"Mallet contact",paper,tiny);g.center({r.x,r.y+6,r.w,14},"point",paper,tiny);}
    else if(f==WithdrawAcceleration){g.center({r.x,r.y-5,r.w,14},"Withdrawal",paper,tiny);g.center({r.x,r.y+6,r.w,14},"acceleration",paper,tiny);}
    else g.center({r.x,r.y,r.w,20},labelText,q.enabled(f)?paper:muted,r.w<111?tiny:smallBold);
    auto d=dial(f);auto readout=d.value;const auto label=f==foundry::execution::Velocity&&!q[VelocitySource]?"Incoming":Recipe::choice(f,q[f]);if(label)d.value={};d.paint(g,input,entryTag+f,q[f],specs[f].low,specs[f].high,{specs[f].unit},-1,q.enabled(f)?amber:muted);if(label)g.center(readout,label,amber,tiny);
    if(int v=specs[f].variation;v>=0)dial(f,true).paint(g,input,entryTag+v,q[v],0,100,{"%"});
   }
   for(int f:{CloseCurve,ReleaseCurve}){auto box=selectBox(f);g.text(box.x,box.y-5,specs[f].label,sand);g.button(box,Recipe::choice(f,q[f]));}
   const double total=std::max(100,(q[CloseOn]?q[CloseDelay]+q[CloseTime]:0)+(q[ReleaseOn]?q[ReleaseDelay]+q[Release]:0));bool ghost=q[ReleaseOn]&&(!q[Grip]||q[GripRemaining]==100);
   for(int i=0;i<100;i++){double t=total*i/100,nt=total*(i+1)/100;
    g.line(842+2*i,700-int(q.gripAt(t)*.35),844+2*i,700-int(q.gripAt(nt)*.35),teal,2);
    if(ghost&&i%2){auto reference=q;reference.v[GripRemaining]=0;g.line(842+2*i,700-int(reference.gripAt(t,100)*.35),844+2*i,700-int(reference.gripAt(nt,100)*.35),muted);}}
   g.text(842,720,ghost?"Dashed: curve shape only":"Impact                         Time",muted,tiny);
  g.button(cancel,confirmClose?"Discard":"Cancel");g.button(done,draft.createProfile||draft.createLayout?"Create":"Save changes",true);
  g.text(42,758,draft.error.empty()?(confirmClose?"Discard unsaved changes? Click Discard or keep editing.":"Ctrl-click a piano key to configure it."):draft.error.c_str(),draft.error.empty()?muted:amber);
 }
 void preparePreview(foundry::Pose pose,Book b){
  ensure(b);if(cameraNote!=note){resetCamera();cameraNote=note;}
  using namespace pm::ui;using namespace theme;
  const auto r=viewport;
  if(!draft.recipe[Action]){
   if(previewRevision!=draft.revision||previewPixels.empty()){
    previewRevision=draft.revision;auto& q=draft.recipe;pose.group=nullptr;pose.count=1;pose.vibrate=false;pose.mode=0;pose.zoom=1;pose.pan={};
    pose.yaw=cameraYaw;pose.pitch=cameraPitch;
    foundry::Areas::Face faces[]={foundry::Areas::front,foundry::Areas::bend,foundry::Areas::side};
    pose.target={faces[q[Face]],(unsigned char)q[X],(unsigned char)q[Y]};pose.preview={};pose.angle=q[Angle]*.017453293f;pose.grip=q[Grip]*.01f;pose.hand=q[GripY];pose.flash=0;pose.pickup[0].pattern=pose.pickup[1].pattern=0;
    foundry::Mesh mesh;mesh.build(pose);
    float minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
    for(size_t i=0;i<mesh.triangles.size();i++){if(mesh.articulation(i)<0||mesh.articulation(i)>=100)continue;auto v=mesh.triangles[i];minX=std::min(minX,v.x);maxX=std::max(maxX,v.x);minY=std::min(minY,v.y);maxY=std::max(maxY,v.y);}
    float scale=std::min((r.w-24)/(maxX-minX),(r.h-20)/(maxY-minY)),cx=(minX+maxX)*.5f,cy=(minY+maxY)*.5f;
    fitWidth=(maxX-minX)*scale;fitHeight=(maxY-minY)*scale;
    previewPixels.assign(r.w*r.h,0x0d1519);previewDepth.assign(r.w*r.h,1e9f);previewContacts.assign(r.w*r.h,{});
    for(auto& v:mesh.triangles){v.x=r.w*.5f+(v.x-cx)*scale*cameraZoom+cameraX;v.y=r.h*.5f-(v.y-cy)*scale*cameraZoom+cameraY;}
    // Depth-tested variation outline follows the same playable mesh as X/Y.
    foundry::Wall wall(0,pose,faces[q[Face]]);foundry::Vertex previous{};
    const double angle=q[AreaAngle]*.01745329252;
    for(int i=0;i<=64;i++){double a=i*6.283185307/64,u=std::cos(a),v=std::sin(a);if(q[Shape]){double scale=std::max(std::abs(u),std::abs(v));u/=scale;v/=scale;}
     double dx=u*q[XVar]*.01,dy=v*q[YVar]*.01;
     auto current=wall.at(mesh.triangles,q[X]/127.+dx*std::cos(angle)-dy*std::sin(angle),q[Y]/127.+dx*std::sin(angle)+dy*std::cos(angle));current.z-=.0004f;current.color=0xffcde244;
     if(i&&i%2){float dx=current.x-previous.x,dy=current.y-previous.y,length=std::hypot(dx,dy);if(length>.01f){dx*=.8f/length;dy*=.8f/length;auto a=previous,b=previous,c=current,d=current;a.x-=dy;a.y+=dx;b.x+=dy;b.y-=dx;c.x+=dy;c.y-=dx;d.x-=dy;d.y+=dx;mesh.triangles.insert(mesh.triangles.end(),{a,b,c,a,c,d});}}previous=current;
    }
    previewVertices=mesh.triangles;sceneRevision++;
    foundry::Wall pickWalls[]={foundry::Wall(0,pose,foundry::Areas::front),foundry::Wall(0,pose,foundry::Areas::bend),foundry::Wall(0,pose,foundry::Areas::side)};
    for(unsigned i=0;i<mesh.triangles.size();i+=3){auto a=mesh.triangles[i],b=mesh.triangles[i+1],c=mesh.triangles[i+2];
     float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);if(std::abs(det)<.001f)continue;
     int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(r.w-1,int(std::max({a.x,b.x,c.x})));
     int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(r.h-1,int(std::max({a.y,b.y,c.y})));
     for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
      float dx=x-a.x,dy=y-a.y,u=(dx*(c.y-a.y)-dy*(c.x-a.x))/det,v=((b.x-a.x)*dy-(b.y-a.y)*dx)/det;
      if(u<0||v<0||u+v>1)continue;float z=a.z+u*(b.z-a.z)+v*(c.z-a.z);int at=y*r.w+x;if(z>=previewDepth[at])continue;
      unsigned rgb=0;for(int k=0;k<24;k+=8)rgb=(rgb<<8)|unsigned(((a.color>>k)&255)*(1-u-v)+((b.color>>k)&255)*u+((c.color>>k)&255)*v);
      previewDepth[at]=z;previewPixels[at]=rgb;previewContacts[at]={};
      if(i<mesh.overlay&&mesh.articulation(i)>=0&&mesh.articulation(i)<100)for(const auto& wall:pickWalls){auto contact=wall.resolve({i,z,u,v});if(contact.face){previewContacts[at]=contact;break;}}
     }
    }
   }

  }
 }
 bool pickPreview(int x,int y,bool play=true){
  if(draft.recipe[Action]||x<0||y<0||x>=viewport.w||y>=viewport.h||previewContacts.size()!=std::size_t(viewport.w*viewport.h))return false;
  auto p=previewContacts[y*viewport.w+x];if(!p.face)return false;
  draft.edit(Face,p.face==foundry::Areas::front?0:p.face==foundry::Areas::bend?1:2);draft.edit(X,p.x);draft.edit(Y,p.y);if(play){audition=true;pickSerial++;}return true;
 }
 void preview(pm::ui::theme::Brush& g,foundry::Pose pose,Book b){
  using namespace pm::ui;using namespace theme;preparePreview(pose,b);if(!draft.recipe[Action])g.bitmap(viewport,previewPixels.data());
  if(showAffected){
   std::vector<std::array<int,4>> rows;draft.affected(b,[&](int l,int n,int p,bool current){rows.push_back({l,n,p,int(current)});});
   affectedOffset=std::min(affectedOffset,std::max(0,int(rows.size())-28));
   g.frame({230,218,860,390},well);g.text(248,245,"Affected keys",paper,title);g.right(1074,245,"Scroll to browse / click to close",muted,tiny);
   for(int i=0;i<28&&i+affectedOffset<int(rows.size());i++){auto row=rows[i+affectedOffset];char layout[25],text[90];b.layoutName(std::min(row[0],12),layout);
    std::snprintf(text,sizeof text,"%s · MIDI %d · Bell %d",row[0]==13?"New layout":layout,row[1],row[2]+1);
    g.text(248+i%4*209,278+i/4*42,text,row[3]?teal:paper,tiny);
   }
  }
 }
 template<class Write>bool type(unsigned key,pm::ui::Entry& input,Book b,Write){
  if(!open())return false;ensure(b);
  if(showAffected){if(key==27)showAffected=false;return true;}
  if(nameEditing>=0){auto& s=nameEditing?draft.profileName:draft.layoutName;if(key==27||key==13){nameEditing=-1;input.cancel();}else if(key==8){if(!s.empty())s.pop_back();}else if(key>=32&&key<127&&s.size()<24)s+=char(key);draft.dirty=true;return true;}
  if(input.id>=entryTag&&input.id<entryTag+Fields){input.key(key,[&](int id,float v){draft.edit(id-entryTag,v);},[](int,int){});return true;}
  if(key==27){if(draft.dirty&&!confirmClose)confirmClose=true;else{note=-1;draft.note=-1;}return true;}return false;
 }
 template<class Write>bool move(int x,int y,Book b,Write){
  if(!open()||drag<0)return false;ensure(b);
  if(drag>=200){if(drag==200){cameraYaw+=(x-originX)*.012f;cameraPitch=std::clamp(cameraPitch+(y-originY)*.01f,-1.45f,1.45f);}else if(drag==201){cameraX+=x-originX;cameraY+=y-originY;}else cameraZoom=std::clamp(cameraZoom*std::exp((originY-y)*.01f),.25f,4.f);originX=x;originY=y;invalidateCamera();}
  else if(drag==100){double fy=std::clamp((chart.y+chart.h-y)/double(chart.h),0.,1.);draft.edit(X,127*SurfaceMap::inverse(draft.recipe[Face],(x-chart.x)/double(chart.w),fy,surfaceShape));draft.edit(Y,fy*127);}
  else if(drag==102)pickPreview(x-viewport.x,y-viewport.y,false);
  else if(drag==101){draft.edit(XVar,originValue+(x-originX)*100./258);draft.edit(YVar,originVariation+(originY-y)*100./chart.h);}
  else if(dragField>=0)draft.edit(dragField,originValue+(originY-y)*(specs[dragField].high-specs[dragField].low)/160.);
  return true;
 }
 bool scroll(int x,int y,double step,bool control,bool shift,Book b){
  if(!open())return false;ensure(b);if(viewport.contains(x,y)&&!draft.recipe[Action]){cameraZoom=std::clamp(cameraZoom*float(std::exp(step*.08)),.25f,4.f);invalidateCamera();return true;}if(showAffected){affectedOffset=std::max(0,affectedOffset+(step>0?-4:4));return true;}if(control)for(int f:editable)if(visible(f)&&knob(f).contains(x,y)){
   int target=shift?specs[f].variation:f;if(target>=0&&draft.recipe.enabled(target))draft.edit(target,draft.recipe[target]+(step>0?1:-1));return true;}return window.contains(x,y);
 }
 template<class Write>bool down(int x,int y,bool right,pm::ui::Entry& input,Book b,Write write,bool shift=false,int button=1,bool control=false){
  if(!open())return false;ensure(b);drag=-1;dragField=-1;
  auto in=[&](pm::ui::Rect r){return r.contains(x,y);};
  if(!in(window)||in({1050,82,30,26})||in(cancel)){if(draft.dirty&&!confirmClose)confirmClose=true;else{note=-1;draft.note=-1;}return true;}
  if(showAffected){showAffected=false;return true;}
  if(in({966,172,108,27})){showAffected=true;affectedOffset=0;return true;}
  confirmClose=false;input.cancel();nameEditing=-1;
  if(in(done)){if(draft.save(b,write)){note=-1;draft.note=-1;}return true;}
  for(int i=0;i<2;i++)if(in(modeToggle(i))){auto& mode=i?draft.createProfile:draft.createLayout;mode=!mode;if(mode){auto& s=i?draft.profileName:draft.layoutName;s="";nameEditing=i;input.begin(entryTag+Fields+i,pm::ui::Entry::Value);}draft.dirty=true;return true;}
  for(int i=0;i<3;i++)if(in(choice(i))){
   if(i<2&&(i?draft.createProfile:draft.createLayout)){nameEditing=i;input.begin(entryTag+Fields+i,pm::ui::Entry::Value);return true;}
   int direction=right||x<choice(i).cx()?-1:1;
   if(i==0){int l=draft.layout;do{l=(l+direction+13)%13;}while(!b.layoutUsed(l));draft.layout=l;}
   if(i==1)draft.select(b,(draft.profile+direction+16)%16);
   if(i==2)draft.part=(draft.part+direction+b.slots)%b.slots;draft.dirty=true;return true;
  }
  if(in({42,174,83,28})||in({130,174,83,28})){draft.edit(Action,x>=130);return true;}
  if(draft.recipe[Action]&&in({492,360,136,34})){audition=true;return true;}
  if(!draft.recipe[Action]){
   for(int i=0;i<5;i++)if(in({442+i*62,251,59,28})){if(i<2)cameraMode=i;else if(i==4)resetCamera();else{cameraZoom=std::clamp(cameraZoom*(i==2?.8f:1.25f),.25f,4.f);invalidateCamera();}return true;}
   if(in(viewport)){if(button==2||control||shift){drag=200+(control?2:shift?1:cameraMode);originX=x;originY=y;}else if(pickPreview(x-viewport.x,y-viewport.y)){if(!right)drag=102;}return true;}
   if(in({936,229,140,22})){draft.edit(WithdrawOn,!draft.recipe[WithdrawOn]);return true;}
  for(int i=0;i<7;i++){auto r=mapTool(i);r.y=251;r.w=39;if(in(r)){if(i<3){draft.edit(Face,i);resetCamera();}else if(i<5)draft.edit(Shape,i-3);else if(i==5)audition=true;else surfaceShape=!surfaceShape;return true;}}
  if(in(chart)){if(right){audition=true;return true;}drag=pm::ui::shiftDialDrag?101:100;originX=x;originY=y;originValue=draft.recipe[XVar];originVariation=draft.recipe[YVar];if(drag==100)move(x,y,b,write);return true;}
  }
  if(in({350,511,155,26})){draft.edit(CloseOn,!draft.recipe[CloseOn]);return true;}
  if(in({205,511,122,24})){draft.edit(ReleaseOn,!draft.recipe[ReleaseOn]);return true;}
  for(int f:{ReleaseCurve,CloseCurve,VelocitySource})if(in(selectBox(f))&&draft.recipe.enabled(f)){draft.edit(f,(draft.recipe[f]+(right?specs[f].high:1))%(specs[f].high+1));return true;}
  for(int f:editable)if(visible(f))for(bool outer:{true,false}){
   int target=outer?specs[f].variation:f;if(target<0||!draft.recipe.enabled(target))continue;auto d=dial(f,outer);if(d.contains(x,y)){if(!outer&&Recipe::choice(f,draft.recipe[f])&&d.value.contains(x,y)){draft.edit(f,(draft.recipe[f]+(right?specs[f].high:1))%(specs[f].high+1));return true;}if(!d.start(input,entryTag+target,x,y,{specs[target].unit})){drag=target;dragField=target;originY=y;originValue=draft.recipe[target];}return true;}}
  return true;
 }
};
}