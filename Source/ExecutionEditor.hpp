// SPDX-License-Identifier: MIT
#pragma once
#include "ExecutionProfile.hpp"
#include "Art.hpp"
#include "vendor/pulso/common/include/pm/ui/key_editor.hpp"

namespace foundry::execution {
// The same draft and save transaction is used by the native and HTML adapters.
struct Editor:pm::ui::KeyEditor {
 mutable Draft draft;
 bool audition=false,confirmClose=false;
 int dragField=-1,originX=0,originY=0;double originValue=0,originVariation=0;
 int nameEditing=-1,affectedOffset=0;bool showAffected=false;
 std::vector<unsigned> previewPixels;std::vector<float> previewDepth;int previewRevision=-1;
 static constexpr pm::ui::Rect window{16,72,1088,708},map{42,267,258,214},done{950,738,130,30},cancel{852,738,86,30};
 static constexpr int entryTag=31000;
 static constexpr pm::ui::Rect choice(int i){return {42+i*336,130,278,34};}
 static constexpr pm::ui::Rect modeToggle(int i){auto r=choice(i);return {r.x+r.w+6,r.y,34,34};}
 static constexpr pm::ui::Rect gripSwitch{280,584,32,18};
 static constexpr pm::ui::Rect mapTool(int i){return {42+i*45,226,40,30};}
 static constexpr pm::ui::Rect selectBox(int field){
  if(field==Technique)return {788,274,132,30};if(field==ContactPoint)return {936,274,138,30};
  if(field==ReleaseCurve)return {842,621,208,30};if(field==VelocitySource)return {788,318,132,27};return {};
 }
 static constexpr pm::ui::Rect knob(int f){
  switch(f){case X:return {314,250,110,90};case Y:return {314,350,110,90};case AreaAngle:return {314,450,110,90};
   case foundry::execution::Velocity:return {788,356,132,98};case Angle:return {936,356,138,98};
   case GlideSpeed:return {860,459,132,100};case SecondDelay:return {788,459,132,100};case SecondStrength:return {936,459,138,100};
   case Grip:return {40,607,170,104};case Release:return {226,607,170,104};case ReleaseDelay:return {412,607,170,104};case GripRemaining:return {598,607,170,104};default:return {};}
 }
 void ensure(Book b)const{if(open()&&draft.note!=note)draft.load(b,note,preferred);}
 pm::play::Route selection(Book b)const{ensure(b);return {draft.part,draft.profile};}
 void choose(int n,int d){pm::ui::KeyEditor::choose(n,d);draft.note=-1;confirmClose=false;nameEditing=-1;showAffected=false;previewRevision=-1;}
 pm::play::Profile point(Book b)const{ensure(b);auto p=b.read({draft.part,draft.profile});auto& q=draft.recipe;
  p.v[pm::play::X]=q[X];p.v[pm::play::Y]=q[Y];p.v[pm::play::SpreadX]=std::lround(q[XVar]*1.27);p.v[pm::play::SpreadY]=std::lround(q[YVar]*1.27);p.v[pm::play::Rotation]=q[AreaAngle];p.v[pm::play::Shape]=q[Shape];p.v[pm::play::Face]=q[Face];return p;
 }
 template<class Build>void project(pm::ui::theme::Brush&,pm::ui::Rect,Book b,Build){ensure(b);guide.clear();}
 void legend(pm::ui::theme::Brush&,Book,int)const{}
 static pm::ui::Dial dial(int f,bool outer=false){auto r=knob(f);bool paired=specs[f].variation>=0;int side=r.w<=110?48:58;
  return {{r.cx()-side/2,r.y+24,side,side},{r.x+(outer?r.w/2:0),r.y+r.h-17,paired?r.w/2:r.w,18},{},paired?(outer?2:1):0};}
 bool visible(int f)const{return (f!=GlideSpeed&&f!=SecondDelay&&f!=SecondStrength)||(f==GlideSpeed?draft.recipe[Technique]==1:draft.recipe[Technique]==2);}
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
   g.frame({30,218,736,352},surface);g.text(42,242,"Strike position",paper,title);
   constexpr const char* tools[]={"Front","Bend","Side","( )","[ ]","Hit"};
   for(int i=0;i<6;i++){auto r=mapTool(i);r.y=251;r.w=39;g.button(r,tools[i],i<3?q[Face]==i:i<5?q[Shape]==i-3:false);}
   const Rect chart{42,289,258,214};g.frame(chart,well,6);g.line(chart.cx(),chart.y,chart.cx(),chart.y+chart.h,edge);g.line(chart.x,chart.cy(),chart.x+chart.w,chart.cy(),edge);
   int x=chart.x+q[X]*chart.w/127,y=chart.y+chart.h-q[Y]*chart.h/127;double a=q[AreaAngle]*.01745329252;
   int px=0,py=0;for(int i=0;i<=64;i++){double t=i*6.283185307/64,u=std::cos(t),v=std::sin(t);if(q[Shape]){double d=std::max(std::abs(u),std::abs(v));u/=d;v/=d;}
    double dx=u*q[XVar]*chart.w/100.,dy=v*q[YVar]*chart.h/100.;int nx=std::clamp(x+int(dx*std::cos(a)-dy*std::sin(a)),chart.x,chart.x+chart.w),ny=std::clamp(y-int(dx*std::sin(a)+dy*std::cos(a)),chart.y,chart.y+chart.h);if(i&&i%2)g.line(px,py,nx,ny,teal,2);px=nx;py=ny;}
   g.arc(x,y,7,0,6.2831853,amber,3);g.text(42,530,"Drag: aim  /  Shift-drag: variation",muted,tiny);g.text(42,546,"Right-click: strike",sand,tiny);
   g.frame({778,218,312,352},surface);g.text(792,242,"Strike",paper,title);
   for(int f:{Technique,ContactPoint,VelocitySource}){auto r=selectBox(f);g.text(r.x,r.y-10,specs[f].label,sand,smallBold);const char* options=f==Technique?(q[f]==0?"Direct strike":q[f]==1?"Glancing stroke":"Double contact"):f==ContactPoint?(q[f]==0?"Tip":q[f]==1?"Shoulder":"Shaft"):(q[f]?"Fixed":"From MIDI");g.button(r,options);}

   g.frame({30,576,1060,154},surface);g.text(42,600,"Grip controls",paper,title);g.text(193,600,"Release",paper,title);
   g.fill(gripSwitch,q[ReleaseOn]?teal:edge,9);g.fill({gripSwitch.x+(q[ReleaseOn]?16:2),gripSwitch.y+2,14,14},q[ReleaseOn]?ink:muted,7);
   g.right(1072,600,"Hand damping and release",muted);
   for(int f:{X,Y,AreaAngle,foundry::execution::Velocity,Angle,GlideSpeed,SecondDelay,SecondStrength,Grip,Release,ReleaseDelay,GripRemaining})if(visible(f)){
    auto r=knob(f);g.center({r.x,r.y,r.w,20},specs[f].label,q.enabled(f)?paper:muted,smallBold);
    auto d=dial(f);d.paint(g,input,entryTag+f,q[f],specs[f].low,specs[f].high,{specs[f].unit},-1,q.enabled(f)?amber:muted);
    if(int v=specs[f].variation;v>=0)dial(f,true).paint(g,input,entryTag+v,q[v],0,100,{"%"});
   }
   auto box=selectBox(ReleaseCurve);g.text(box.x,617,"Release curve",sand);g.button(box,q[ReleaseCurve]==0?"Linear":q[ReleaseCurve]==1?"Fast opening":"S-curve");
   const double total=std::max(100,q[ReleaseDelay]+q[Release]);bool ghost=q[ReleaseOn]&&(!q[Grip]||q[GripRemaining]==100);
   for(int i=0;i<100;i++){double t=total*i/100,nt=total*(i+1)/100;
    g.line(842+2*i,700-int(q.gripAt(t)*.35),844+2*i,700-int(q.gripAt(nt)*.35),teal,2);
    if(ghost&&i%2){auto reference=q;reference.v[GripRemaining]=0;g.line(842+2*i,700-int(reference.gripAt(t,100)*.35),844+2*i,700-int(reference.gripAt(nt,100)*.35),muted);}}
   g.text(842,720,ghost?"Dashed: curve shape only":"Impact                         Time",muted,tiny);
  }else{g.frame({30,218,1060,512},surface);g.center({30,380,1060,40},"Choke stops the selected bell without a new strike.",paper,title);g.button({492,440,136,34},"Preview choke");}
  g.button(cancel,confirmClose?"Discard":"Cancel");g.button(done,draft.createProfile||draft.createLayout?"Create":"Save changes",true);
  g.text(42,758,draft.error.empty()?(confirmClose?"Discard unsaved changes? Click Discard or keep editing.":"Ctrl-click a piano key to configure it."):draft.error.c_str(),draft.error.empty()?muted:amber);
 }
 void preview(pm::ui::theme::Brush& g,foundry::Pose pose,Book b){
  using namespace pm::ui;using namespace theme;
  const Rect r{442,289,310,257};
  if(!draft.recipe[Action]){
   if(previewRevision!=draft.revision||previewPixels.empty()){
    previewRevision=draft.revision;auto& q=draft.recipe;pose.group=nullptr;pose.count=1;pose.vibrate=false;pose.mode=0;pose.zoom=1;pose.pan={};
    pose.yaw=q[Face]==2?1.5707963f:q[Face]==1?.785398f:.22f;pose.pitch=-.12f;
    foundry::Areas::Face faces[]={foundry::Areas::front,foundry::Areas::bend,foundry::Areas::side};
    pose.target={faces[q[Face]],(unsigned char)q[X],(unsigned char)q[Y]};pose.preview={};pose.angle=q[Angle]*.017453293f;pose.grip=q[Grip]*.01f;pose.flash=0;
    foundry::Mesh mesh;mesh.build(pose);
    float minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
    for(size_t i=0;i<mesh.triangles.size();i++){if(mesh.articulation(i)<0||mesh.articulation(i)>=100)continue;auto v=mesh.triangles[i];minX=std::min(minX,v.x);maxX=std::max(maxX,v.x);minY=std::min(minY,v.y);maxY=std::max(maxY,v.y);}
    float scale=std::min((r.w-24)/(maxX-minX),(r.h-20)/(maxY-minY)),cx=(minX+maxX)*.5f,cy=(minY+maxY)*.5f;
    previewPixels.assign(r.w*r.h,0x0d1519);previewDepth.assign(r.w*r.h,1e9f);
    for(auto& v:mesh.triangles){v.x=r.w*.5f+(v.x-cx)*scale;v.y=r.h*.5f-(v.y-cy)*scale;}
    for(unsigned i=0;i<mesh.triangles.size();i+=3){auto a=mesh.triangles[i],b=mesh.triangles[i+1],c=mesh.triangles[i+2];
     float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);if(std::abs(det)<.001f)continue;
     int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(r.w-1,int(std::max({a.x,b.x,c.x})));
     int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(r.h-1,int(std::max({a.y,b.y,c.y})));
     for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
      float dx=x-a.x,dy=y-a.y,u=(dx*(c.y-a.y)-dy*(c.x-a.x))/det,v=((b.x-a.x)*dy-(b.y-a.y)*dx)/det;
      if(u<0||v<0||u+v>1)continue;float z=a.z+u*(b.z-a.z)+v*(c.z-a.z);int at=y*r.w+x;if(z>=previewDepth[at])continue;
      unsigned rgb=0;for(int k=0;k<24;k+=8)rgb=(rgb<<8)|unsigned(((a.color>>k)&255)*(1-u-v)+((b.color>>k)&255)*u+((c.color>>k)&255)*v);
      previewDepth[at]=z;previewPixels[at]=rgb;
     }
    }
   }
   g.bitmap(r,previewPixels.data());
  }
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
  if(drag==100){draft.edit(X,(x-42)*127./258);draft.edit(Y,(503-y)*127./214);}
  else if(drag==101){draft.edit(XVar,originValue+(x-originX)*100./258);draft.edit(YVar,originVariation+(originY-y)*100./214);}
  else if(dragField>=0)draft.edit(dragField,originValue+(originY-y)*(specs[dragField].high-specs[dragField].low)/160.);
  return true;
 }
 bool scroll(int x,int y,double step,bool control,bool shift,Book b){
  if(!open())return false;ensure(b);if(showAffected){affectedOffset=std::max(0,affectedOffset+(step>0?-4:4));return true;}if(control)for(int f:{X,Y,AreaAngle,foundry::execution::Velocity,Angle,GlideSpeed,SecondDelay,SecondStrength,Grip,Release,ReleaseDelay,GripRemaining})if(visible(f)&&knob(f).contains(x,y)){
   int target=shift?specs[f].variation:f;if(target>=0&&draft.recipe.enabled(target))draft.edit(target,draft.recipe[target]+(step>0?1:-1));return true;}return window.contains(x,y);
 }
 template<class Write>bool down(int x,int y,bool right,pm::ui::Entry& input,Book b,Write write,bool=false){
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
  if(draft.recipe[Action]){if(in({492,440,136,34}))audition=true;return true;}
  for(int i=0;i<6;i++){auto r=mapTool(i);r.y=251;r.w=39;if(in(r)){if(i<3)draft.edit(Face,i);else if(i<5)draft.edit(Shape,i-3);else audition=true;return true;}}
  if(in({42,289,258,214})){if(right){audition=true;return true;}drag=pm::ui::shiftDialDrag?101:100;originX=x;originY=y;originValue=draft.recipe[XVar];originVariation=draft.recipe[YVar];if(drag==100)move(x,y,b,write);return true;}
  if(in({193,581,122,24})){draft.edit(ReleaseOn,!draft.recipe[ReleaseOn]);return true;}
  for(int f:{Technique,ContactPoint,VelocitySource,ReleaseCurve})if(in(selectBox(f))&&draft.recipe.enabled(f)){draft.edit(f,(draft.recipe[f]+(right?specs[f].high:1))%(specs[f].high+1));return true;}
  for(int f:{X,Y,AreaAngle,foundry::execution::Velocity,Angle,GlideSpeed,SecondDelay,SecondStrength,Grip,Release,ReleaseDelay,GripRemaining})if(visible(f))for(bool outer:{true,false}){
   int target=outer?specs[f].variation:f;if(target<0||!draft.recipe.enabled(target))continue;auto d=dial(f,outer);if(d.contains(x,y)){if(!d.start(input,entryTag+target,x,y,{specs[target].unit})){drag=target;dragField=target;originY=y;originValue=draft.recipe[target];}return true;}}
  return true;
 }
};
}
