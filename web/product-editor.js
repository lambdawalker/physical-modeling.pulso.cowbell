// SPDX-License-Identifier: MIT
import {mountNativeEditor} from './native-editor.js';
import {mountPiano} from './piano.js';
import {createCCAssignment} from './cc-assignment.js';
import {createKnob,knobGroups} from './knob.js';
import pairs from './knob-pairs.js';

const groups={All:null,Play:0,Shell:1,Mallet:2,Player:3,Mix:4,Groove:5,Mount:7,Condition:8,Microphones:9,Room:10,Patterns:11,'Hand bloom':14,Edge:15,Contact:16};
const extraGroups=['Mount','Condition','Microphones','Room','Patterns','Hand bloom','Edge','Contact','FX','Model / I/O'];
const preferenceKey='foundry-html-layout-v1';
const clamp=(value,min,max)=>Math.min(max,Math.max(min,value));

export default async function mountFoundry(plugin,root,options={}){
 const stylesheet=document.createElement('link');stylesheet.rel='stylesheet';stylesheet.href=new URL('./product-editor.css',import.meta.url);
 await new Promise((resolve,reject)=>{stylesheet.onload=resolve;stylesheet.onerror=()=>{stylesheet.remove();reject(new Error('Could not load Foundry layout styles'));};document.head.append(stylesheet);});
 root.classList.add('foundry-instrument');document.body.classList.add('foundry-html');
 root.innerHTML=`
 <div class="foundry-header">
  <div class="foundry-wordmark" aria-hidden="true">FOUNDRY <span>▥</span></div>
  <div class="profile-picker"><button data-action="3" data-value="-1" aria-label="Previous bell profile">‹</button><label><span class="sr-only">Bell profile</span><select class="bell-profile"></select></label><button data-action="3" data-value="1" aria-label="Next bell profile">›</button></div>
  <div class="bell-count"><button class="remove-bell" aria-label="Remove last bell">−</button><output aria-label="Bell count"></output><button class="add-bell" aria-label="Add bell">+</button></div>
 </div>
 <div class="bell-strip" role="group" aria-label="Bells"></div>
 <div class="foundry-workspace">
  <div class="stage-zone"><details class="stage-panel" open>
   <summary><span>3D VIEW</span><span>Collapse −</span></summary>
   <div class="stage-card"><div class="stage-actions"><button data-group="Microphones">Mic</button><button data-group="FX">FX</button><button data-group="Model / I/O">Model / I/O</button><button class="vibration" data-action="10" aria-label="Vibration preview" aria-pressed="false">Vibration</button></div>
    <div class="stage-canvas"><canvas tabindex="0" aria-label="Playable 3D instrument"></canvas></div>
    <div class="stage-footer"><span class="stage-caption">Bell 1</span><button class="focus-bell" data-action="8">Focus bell</button><button data-action="9">Reset view</button></div>
   </div>
   <details class="camera-settings"><summary>Camera controls</summary><div class="camera"><button data-orbit="-40">Orbit left</button><button data-orbit="40">Orbit right</button><button data-zoom="1">Zoom in</button><button data-zoom="-1">Zoom out</button></div></details>
  </details><div class="portrait-dock-host"></div></div>
  <div class="width-divider" role="separator" tabindex="0" aria-label="Stage width" aria-orientation="vertical" aria-valuemin="30" aria-valuemax="65"></div>
  <section class="controls-panel" aria-label="Sound controls">
   <div class="controls-heading"><button class="stage-restore" aria-label="Expand 3D view">3D +</button><h2>All</h2><span class="selected-bell">BELL 1</span><label class="search-label"><span class="sr-only">Find a parameter</span><input type="search" placeholder="Search controls" aria-label="Find a parameter"></label></div>
   <div class="controls-scroll"><div class="knobs"></div><div class="library-panel" hidden><h3>Presets</h3><p>Save or load the same sound in either web interface.</p><button data-preset="save">Save preset</button><button data-preset="load">Load preset</button><p>The native kit browser and pattern editor are available in Native UI.</p></div></div>
   <div class="paging"><button class="previous" aria-label="Previous controls">‹</button><span></span><button class="next" aria-label="Next controls">›</button></div>
  </section>
 </div>
 <div class="height-divider" role="separator" tabindex="0" aria-label="Workspace height" aria-orientation="horizontal" aria-valuemin="280" aria-valuemax="700"></div>
 <nav class="foundry-tabs" aria-label="Control groups"></nav>
 <div class="foundry-performance"><div class="landscape-dock-host"></div><section class="piano-dock" aria-label="Performance keyboard"><div class="piano-bar"><button class="octave-down" aria-label="Previous octave">− Octave</button><span class="keyboard-hint">Hover piano or scene · type to play</span><button class="octave-up" aria-label="Next octave">+ Octave</button><details><summary>Keyboard settings</summary><div class="piano-tools"><label>First MIDI note <input class="first-note" type="number" min="0" max="127" value="54"></label><label>Velocity <input class="velocity" type="number" min="1" max="127" value="112"></label></div></details></div><div class="piano" aria-label="Piano keyboard"></div></section></div>
 <details class="experimental"><summary>Playing tips</summary><p>Amber center: value. Teal ring: variation. Shift-drag the center to change variation. Tap a number to type or a CC badge to assign a controller. Drag the scene to orbit; use Camera controls to zoom on touch screens.</p><p>Search includes every exposed parameter, across all bells. X/Y and velocity in the performance dock are local audition settings; incoming MIDI keeps its own aim.</p></details>`;
 const node=plugin.audioNode,info=await node.getParameterInfo(),entries=knobGroups(info,pairs),abort=new AbortController();
 const on=(target,type,fn,opts={})=>target.addEventListener(type,fn,{...opts,signal:abort.signal});
 const $=selector=>root.querySelector(selector),portrait=matchMedia('(max-width:900px) and (orientation:portrait)');
 let view,keyboard,layout,values=[],category='All',page=0,selection=-1,slotSignature='',disposed=false;
 const widgets=new Map(),dockWidgets=new Map();
 let prefs={collapsed:false,width:48,height:430};
 try{const saved=JSON.parse(localStorage.getItem(preferenceKey));if(saved){prefs={collapsed:!!saved.collapsed,width:clamp(Number(saved.width)||48,30,65),height:clamp(Number(saved.height)||430,280,700)};}}catch{}
 const save=()=>{try{localStorage.setItem(preferenceKey,JSON.stringify(prefs));}catch{}};
 const updateWidgets=()=>{for(const bank of [widgets,dockWidgets])for(const [id,list]of bank)for(const w of list)w.update(values[id]);};
 const set=(id,value)=>{const p=info[id];if(!p||!Number.isFinite(value))return;value=clamp(value,p.minValue,p.maxValue);if(p.discreteStep)value=Math.round(value);values[id]=value;updateWidgets();node.setParameterValues({[id]:{id,value,normalized:false}}).catch(options.report);};
 const action=(id,value=0,other=0)=>{view.editor._pulso_ui_action(id,value,other);refresh();};
 const cc=createCCAssignment(root,{info,read:id=>view?.editor._pulso_ui_cc(Number(id))??-2,assign:async(id,number)=>{view.editor._pulso_ui_assign_cc(Number(id),number);await view.update();updateWidgets();},report:options.report});
 function knob(id,bank=widgets){id=String(id);if(!info[id])return document.createElement('span');const card=createKnob({id,depth:pairs[id],info,get:id=>values[id],set,cc,register:(id,w)=>{if(!bank.has(id))bank.set(id,[]);bank.get(id).push(w);}});card.querySelector('.knob-title').textContent=info[id].label.replace(/^Bell \d+ /,'');return card;}
 function cancelWidgets(bank){for(const list of bank.values())for(const w of list)w.cancel();bank.clear();}
 function matches(){
  const query=$('input[type=search]').value.trim().toLowerCase();
  if(query)return entries.filter(({id,depth})=>[id,depth].filter(Boolean).some(key=>info[key].label.toLowerCase().includes(query)));
  let ids;
  if(category==='All')ids=[...new Set([...layout.groups[0],String(layout.gesture),...Object.values(layout.groups).flat()])];
  else if(category==='FX'||category==='Model / I/O'){
   const regex=category==='FX'?/reverb|echo|delay|filter|compress|drive|wet|dry|chorus|flanger|phaser|limiter|equaliz|gain/i:/model|enable|output|channel|quality|physical|sympathetic|vibration|microphone/i;
   return entries.filter(({id})=>Number(id)>=layout.parameterCount&&regex.test(info[id].label));
  }else ids=category==='Play'?[...layout.groups[0],String(layout.gesture)]:layout.groups[groups[category]]||[];
  return ids.filter(id=>info[id]).map(id=>({id,depth:pairs[id]}));
 }
 function draw(){
  if(!layout)return;cancelWidgets(widgets);$('.knobs').replaceChildren();
  const library=category==='Library'&&!$('input[type=search]').value;
  $('.library-panel').hidden=!library;$('.knobs').hidden=library;$('.paging').hidden=library;
  $('.controls-heading h2').textContent=category;
  for(const button of root.querySelectorAll('[data-category]'))button.setAttribute('aria-pressed',String(button.dataset.category===category));
  if(library)return;
  const found=matches(),size=portrait.matches?12:prefs.collapsed?24:12,pages=Math.max(1,Math.ceil(found.length/size));page=clamp(page,0,pages-1);
  for(const {id}of found.slice(page*size,page*size+size))$('.knobs').append(knob(id));
  $('.paging span').textContent=`${page+1} / ${pages} · ${found.length} controls`;
  $('.previous').disabled=page===0;$('.next').disabled=page+1===pages;$('.controls-scroll').scrollTop=0;updateWidgets();
 }
 function choose(name){category=name;page=0;$('input[type=search]').value='';more.querySelector('select').value=extraGroups.includes(name)?name:'';draw();}
 const nav=$('.foundry-tabs');
 for(const name of ['All','Play','Shell','Mallet','Player','Mix','Groove','Library']){const b=document.createElement('button');b.textContent=name;b.dataset.category=name;on(b,'click',()=>choose(name));nav.append(b);}
 const more=document.createElement('label');more.className='more-groups';more.innerHTML='<span class="sr-only">More control groups</span><select aria-label="More control groups"><option value="">More…</option></select>';
 for(const name of extraGroups)more.firstElementChild.nextElementSibling.add(new Option(name,name));nav.append(more);
 on(more.querySelector('select'),'change',e=>{if(e.target.value)choose(e.target.value);});
 for(const button of root.querySelectorAll('[data-group]'))on(button,'click',()=>choose(button.dataset.group));
 for(const button of root.querySelectorAll('[data-action]'))on(button,'click',()=>action(Number(button.dataset.action),Number(button.dataset.value)||0));
 for(const button of root.querySelectorAll('[data-preset]'))on(button,'click',()=>document.getElementById(button.dataset.preset).click());
 on($('.bell-profile'),'change',e=>action(2,Number(e.target.value)));
 on($('.add-bell'),'click',()=>action(1,layout.count+1));on($('.remove-bell'),'click',()=>action(1,layout.count-1));
 on($('input[type=search]'),'input',()=>{page=0;draw();});
 on($('.previous'),'click',()=>{page--;draw();});on($('.next'),'click',()=>{page++;draw();});

 // Move the same performance dock between layouts; never remount the engine.
 const dock=document.createElement('section');dock.className='gesture-dock';dock.setAttribute('aria-label','Selected bell performance');
 dock.innerHTML='<div class="gesture-knobs"></div><div class="aim-control"><div class="aim-heading"><label>Surface <select class="aim-face"><option value="1">Front</option><option value="3">Bend</option><option value="2">Side</option></select></label><button class="strike">Strike</button></div><div class="aim-pad" tabindex="0" role="group" aria-label="Strike position. Use arrow keys to move, Shift for larger steps."><div class="aim-variation"></div><div class="aim-point"></div></div><div class="aim-values"><label>X <input class="aim-x" type="number" min="0" max="127" aria-label="Strike X"></label><label>Y <input class="aim-y" type="number" min="0" max="127" aria-label="Strike Y"></label><select class="aim-shape" aria-label="Variation area shape"><option value="0">Ellipse</option><option value="1">Rectangle</option></select></div><details class="aim-settings"><summary>Position variation</summary><div class="aim-depths"></div></details></div>';
 const d=selector=>dock.querySelector(selector);
 function placeDock(){(portrait.matches?$('.portrait-dock-host'):$('.landscape-dock-host')).append(dock);}
 function buildDock(){
  cancelWidgets(dockWidgets);d('.gesture-knobs').replaceChildren(knob(layout.gesture,dockWidgets),knob(layout.grip,dockWidgets));
  // Native gesture names complement the numeric knob without changing its IDs.
  const gestureName=document.createElement('select');gestureName.className='gesture-name';gestureName.setAttribute('aria-label','Gesture');
  for(const [i,name]of (catalog.gestures||[]).entries())gestureName.add(new Option(name,i));
  gestureName.onchange=()=>set(String(layout.gesture),Number(gestureName.value));d('.gesture-knobs').firstChild.append(gestureName);
  d('.aim-depths').replaceChildren();
  for(const [title,id]of [['X variation',layout.xDepth],['Y variation',layout.yDepth],['Velocity variation',layout.velocityDepth]]){
   const card=knob(id,dockWidgets);card.querySelector('.knob-title').textContent=title;d('.aim-depths').append(card);
  }
 }
 function updateDock(){
  for(const [selector,value]of [['.aim-x',layout.x],['.aim-y',layout.y],['.aim-face',layout.face],['.aim-shape',values[layout.shape]??0],['.gesture-name',values[layout.gesture]??0]]){const el=d(selector);if(el&&document.activeElement!==el)el.value=value;}
  if(document.activeElement!==$('.velocity'))$('.velocity').value=layout.velocity;
  d('.aim-point').style.left=`${layout.x/127*100}%`;d('.aim-point').style.top=`${(1-layout.y/127)*100}%`;
  const area=d('.aim-variation');area.style.left=d('.aim-point').style.left;area.style.top=d('.aim-point').style.top;
  area.style.width=`${2*(values[layout.xDepth]||0)}%`;area.style.height=`${2*(values[layout.yDepth]||0)}%`;area.style.borderRadius=Number(values[layout.shape])?'0':'50%';
  d('.aim-pad').setAttribute('aria-label',`Strike position X ${layout.x}, Y ${layout.y}. Arrow keys move; Shift moves faster.`);
 }
 on(d('.aim-face'),'change',e=>action(6,Number(e.target.value)));on(d('.aim-shape'),'change',e=>set(String(layout.shape),Number(e.target.value)));
 for(const selector of ['.aim-x','.aim-y'])on(d(selector),'change',()=>action(4,Number(d('.aim-x').value),Number(d('.aim-y').value)));
 on($('.velocity'),'change',e=>action(5,Number(e.target.value)));on(d('.strike'),'click',e=>action(7,Number(e.shiftKey)));
 let aimPointer=null;
 const moveAim=e=>{const r=d('.aim-pad').getBoundingClientRect();action(4,clamp((e.clientX-r.left)/r.width*127,0,127),clamp((1-(e.clientY-r.top)/r.height)*127,0,127));};
 on(d('.aim-pad'),'pointerdown',e=>{if(e.button||aimPointer!==null)return;e.preventDefault();aimPointer=e.pointerId;d('.aim-pad').setPointerCapture(e.pointerId);d('.aim-pad').focus({preventScroll:true});moveAim(e);});
 on(d('.aim-pad'),'pointermove',e=>{if(e.pointerId===aimPointer)moveAim(e);});
 for(const type of ['pointerup','pointercancel','lostpointercapture'])on(d('.aim-pad'),type,()=>aimPointer=null);
 on(d('.aim-pad'),'keydown',e=>{if(!['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(e.key))return;e.preventDefault();const step=e.shiftKey?8:1;action(4,layout.x+(e.key==='ArrowRight'?step:e.key==='ArrowLeft'?-step:0),layout.y+(e.key==='ArrowUp'?step:e.key==='ArrowDown'?-step:0));});

 let catalog={};
 function receive(next){
  layout=next;if(next.profiles){catalog=next;for(const p of next.profiles)$('.bell-profile').add(new Option(p.name,p.id));}
  const signature=JSON.stringify([next.bell,next.slots]);
  if(signature!==slotSignature){slotSignature=signature;const strip=$('.bell-strip');strip.replaceChildren();
   for(let i=0;i<Math.min(next.max,next.count+1);i++){const b=document.createElement('button'),slot=next.slots[i];b.className='bell-slot';b.setAttribute('aria-pressed',String(i===next.bell));b.setAttribute('aria-label',slot?`Select bell ${i+1}: ${slot.name}`:`Add bell ${i+1}`);const n=document.createElement('span');n.textContent=String(i+1).padStart(2,'0');const code=document.createElement('strong');code.textContent=slot?slot.code:'+';b.append(n,code);b.onclick=()=>action(0,i);strip.append(b);}const selected=strip.children[next.bell];if(selected){const x=selected.offsetLeft-strip.offsetLeft;strip.scrollLeft=clamp(strip.scrollLeft,x+selected.offsetWidth-strip.clientWidth,x);}
  }
  $('.bell-count output').textContent=next.count;$('.remove-bell').disabled=next.count===1;$('.add-bell').disabled=next.count===next.max;
  if(document.activeElement!==$('.bell-profile'))$('.bell-profile').value=next.profile;
  $('.selected-bell').textContent=`BELL ${next.bell+1}`;$('.stage-caption').textContent=`Bell ${next.bell+1} · ${next.slots[next.bell].name}`;
  $('.focus-bell').textContent=next.rack?'Focus bell':'Show rack';$('.vibration').setAttribute('aria-pressed',String(next.vibration));
  if(selection!==next.bell){selection=next.bell;page=0;buildDock();draw();}updateDock();
 }
 const refresh=()=>view?.editor._pulso_ui_layout(0);
 view=await mountNativeEditor(plugin,$('canvas'),{...options,sceneOnly:true,onLayout:receive,onSnapshot:snapshot=>{values=snapshot;refresh();updateWidgets();keyboard?.update();},onMidi:(s,k,v)=>{keyboard?.midi(s,k,v);options.onMidi?.(s,k,v);}});
 view.editor._pulso_ui_layout(1);placeDock();keyboard=mountPiano(root,view,plugin.descriptor.name);
 // Fit the native projection without stretching it or changing hit coordinates.
 const sceneSize=new ResizeObserver(()=>{const area=$('.stage-canvas'),canvas=$('canvas'),ratio=view.editor._pulso_ui_scene_width()/view.editor._pulso_ui_scene_height()||604/376;canvas.style.width=Math.max(0,Math.min(area.clientWidth,area.clientHeight*ratio))+'px';});
 sceneSize.observe($('.stage-canvas'));
 function applyLayout(){root.classList.toggle('stage-collapsed',prefs.collapsed);root.style.setProperty('--stage-width',`${prefs.width}%`);root.style.setProperty('--workspace-height',`${prefs.height}px`);$('.width-divider').setAttribute('aria-valuenow',Math.round(prefs.width));$('.height-divider').setAttribute('aria-valuenow',Math.round(prefs.height));view.setSceneVisible(!prefs.collapsed);placeDock();draw();}
 $('.stage-panel').open=!prefs.collapsed;applyLayout();
 on($('.stage-panel'),'toggle',()=>{const collapsed=!$('.stage-panel').open;if(collapsed===prefs.collapsed)return;prefs.collapsed=collapsed;applyLayout();save();});
 on($('.stage-restore'),'click',()=>{$('.stage-panel').open=true;});
 on(portrait,'change',()=>{page=0;placeDock();draw();});
 function splitter(selector,key,min,max,step,position){const el=$(selector);let pointer=null,start=0,value=0;
  const change=next=>{prefs[key]=clamp(next,min,max);root.style.setProperty(key==='width'?'--stage-width':'--workspace-height',prefs[key]+(key==='width'?'%':'px'));el.setAttribute('aria-valuenow',Math.round(prefs[key]));};
  on(el,'pointerdown',e=>{if(e.button||pointer!==null)return;e.preventDefault();pointer=e.pointerId;start=position(e);value=prefs[key];el.setPointerCapture(pointer);});
  on(el,'pointermove',e=>{if(pointer===e.pointerId)change(value+position(e)-start);});
  for(const type of ['pointerup','pointercancel','lostpointercapture'])on(el,type,()=>{pointer=null;save();});
  on(el,'keydown',e=>{if(['ArrowLeft','ArrowUp','ArrowRight','ArrowDown','Home','End'].includes(e.key)){e.preventDefault();change(e.key==='Home'?min:e.key==='End'?max:prefs[key]+(['ArrowRight','ArrowDown'].includes(e.key)?step:-step));save();}});
 }
 splitter('.width-divider','width',30,65,2,e=>e.clientX/$('.foundry-workspace').clientWidth*100);splitter('.height-divider','height',280,700,20,e=>e.clientY);
 for(const button of root.querySelectorAll('[data-orbit],[data-zoom]'))on(button,'click',()=>{const e=view.editor,scale=view.logicalWidth/1120,x=(e._pulso_ui_scene_x()+e._pulso_ui_scene_width()/2)*scale,y=(e._pulso_ui_scene_y()+e._pulso_ui_scene_height()/2)*scale;if(button.dataset.orbit){e._pulso_ui_mouse(x,y,3,1,0);e._pulso_ui_motion(x+Number(button.dataset.orbit),y,0);e._pulso_ui_mouse(x+Number(button.dataset.orbit),y,3,0,0);}else e._pulso_ui_scroll(x,y,0,Number(button.dataset.zoom),0);});
 on(window,'blur',()=>{aimPointer=null;keyboard.release();for(const bank of [widgets,dockWidgets])for(const list of bank.values())for(const w of list)w.cancel();});
 return {...view,releasePerformance(){view.releaseKeyboard();keyboard.release();},dispose(){if(disposed)return;disposed=true;sceneSize.disconnect();keyboard.dispose();abort.abort();view.dispose();stylesheet.remove();document.body.classList.remove('foundry-html');root.classList.remove('foundry-instrument','stage-collapsed');root.style.removeProperty('--stage-width');root.style.removeProperty('--workspace-height');root.replaceChildren();}};
}
