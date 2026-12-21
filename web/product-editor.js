// SPDX-License-Identifier: MIT
import {mountNativeEditor} from './native-editor.js';
import {mountPiano} from './piano.js';
import {createCCAssignment} from './cc-assignment.js';
import {createKnob,knobGroups} from './knob.js';
import pairs from './knob-pairs.js';
import {icon} from './product-icons.js';
import {cameraMemory} from './product-camera.js';
import {mountKeyConfig} from './product-key-config.js';
import {visibleParameters} from './parameter-ui.js';
import {mountStudio} from './product-studio.js';
import {mountRecording} from './product-recording.js';
import {mountWorkbench} from './product-workbench.js';

const groups={All:null,Play:0,Shell:1,Mallet:2,Player:3,Mix:4,Groove:5,Mount:7,Condition:8,Microphones:9,Room:10,Arrange:11};
const groupNames={Condition:'Metal',Microphones:'Mics'};
const extraGroups=['Mount','Condition','Microphones','Room','Arrange','Steps','FX','Model / I/O','System'];
const preferenceKey='foundry-html-layout-v1';
const clamp=(value,min,max)=>Math.min(max,Math.max(min,value));

export default async function mountFoundry(plugin,root,options={}){
 const stylesheet=document.createElement('link');stylesheet.rel='stylesheet';stylesheet.href=new URL('./product-editor.css',import.meta.url);
 await new Promise((resolve,reject)=>{stylesheet.onload=resolve;stylesheet.onerror=()=>{stylesheet.remove();reject(new Error('Could not load Foundry layout styles'));};document.head.append(stylesheet);});
 root.classList.add('foundry-instrument');document.body.classList.add('foundry-html');
 root.innerHTML=`
 <div class="foundry-header">
  <div class="foundry-wordmark" aria-hidden="true">FOUNDRY ${icon('brand')}</div>
  <div class="profile-picker"><button data-action="3" data-value="-1" aria-label="Previous bell profile">${icon('chevron_left')}</button><label><span class="sr-only">Bell profile</span><select class="bell-profile"></select></label><button data-action="3" data-value="1" aria-label="Next bell profile">${icon('chevron_right')}</button></div>
  <div class="bell-count"><button class="remove-bell" aria-label="Remove last bell">−</button><output aria-label="Bell count"></output><button class="add-bell" aria-label="Add bell">+</button></div>
 </div>
 <div class="bell-bank"><button class="slots-back" aria-label="Previous bells">${icon('chevron_left')}</button><div class="bell-strip" role="group" aria-label="Bells"></div><button class="slots-forward" aria-label="Next bells">${icon('chevron_right')}</button></div>
 <div class="foundry-workspace">
  <div class="stage-zone"><details class="stage-panel" open>
   <summary aria-label="Collapse 3D view" title="Collapse 3D view">${icon('deployed_code')}</summary><div class="stage-modes"><button class="vibration" data-action="10" aria-label="Vibration preview" title="Vibration preview" aria-pressed="false">${icon('graphic_eq')}</button><button class="resonance" data-action="11" aria-label="Resonance preview" title="Resonance preview" aria-pressed="false">${icon('Resonance View')}</button></div>
   <div class="stage-card"><div class="stage-actions"><button data-group="Microphones">${icon('mic')}Mic</button><button data-group="FX">${icon('tune')}FX</button><button data-studio="Bodies">${icon('model')}Model</button><button data-studio="Outputs">${icon('cable')}I/O</button></div>
    <div class="stage-tools"><button class="focus-bell" data-action="8" aria-label="Focus bell" title="Focus bell">${icon('center_focus_strong')}</button><button data-action="9" aria-label="Reset view" title="Reset view">${icon('restart_alt')}</button></div>
    <div class="stage-canvas"><canvas tabindex="0" aria-label="Playable 3D instrument"></canvas></div>
    <div class="stage-footer"><span>Drag to orbit · wheel to zoom</span><span class="stage-caption">BELL 1 ACTIVE</span></div>
   </div>
   <details class="camera-settings"><summary>Camera controls</summary><div class="camera"><button data-orbit="-40">Orbit left</button><button data-orbit="40">Orbit right</button><button data-zoom="1">Zoom in</button><button data-zoom="-1">Zoom out</button></div></details>
  </details><div class="portrait-dock-host"></div></div>
  <div class="width-divider" role="separator" tabindex="0" aria-label="Stage width" aria-orientation="vertical" aria-valuemin="30" aria-valuemax="65"></div>
  <section class="controls-panel" aria-label="Sound controls">
   <div class="controls-heading"><button class="stage-restore" aria-label="Expand 3D view">${icon('deployed_code')}</button><h2>All</h2><span class="breadcrumb-divider">/</span><span class="selected-bell">BELL 1</span><span class="breadcrumb-divider">/</span><span class="channel-label">CH 1</span><label class="search-label"><span class="sr-only">Find a parameter</span>${icon('search')}<input type="search" placeholder="Search knobs…" aria-label="Find a parameter" aria-describedby="search-feedback"></label><button class="search-scope" aria-label="Search all slots" aria-pressed="true" title="Search all bells and microphones">All slots</button><button class="clear-search" aria-label="Clear knob search" title="Clear search (Esc)" disabled>×</button></div>
   <div class="controls-scroll"><div class="learn-banner" hidden><span role="status"></span><button class="cancel-learn">Cancel MIDI learn</button></div><p id="search-feedback" class="search-feedback" role="status" hidden></p><div class="knobs"></div><section class="studio-panel" aria-label="Studio" hidden></section><section class="studio-panel recording-panel" aria-label="Mic and FX" hidden></section><section class="studio-panel workbench-panel library-panel" aria-label="Instrument tools" hidden></section><div class="group-actions"></div></div>
  </section>
 </div>
 <div class="height-divider" role="separator" tabindex="0" aria-label="Workspace height" aria-orientation="horizontal" aria-valuemin="280" aria-valuemax="700"></div>
 <nav class="foundry-tabs" aria-label="Control groups"></nav>
 <div class="foundry-performance"><div class="landscape-dock-host"></div><section class="piano-dock" aria-label="Performance keyboard"><div class="piano-bar"><button class="octave-down" aria-label="Previous octave">− Octave</button><span class="keyboard-hint">Ctrl-click key to edit · touch: hold</span><button class="octave-up" aria-label="Next octave">+ Octave</button><details><summary>Keyboard settings</summary><div class="piano-tools"><label>First MIDI note <input class="first-note" type="number" min="0" max="127" value="54"></label><label>Velocity <input class="velocity" type="number" min="1" max="127" value="112"></label></div></details></div><div class="piano" aria-label="Piano keyboard"></div></section></div>
 <details class="experimental"><summary>Playing tips</summary><p>Amber center: value. Teal ring: variation. Shift-drag the center to change variation. Ctrl + wheel changes a knob; Ctrl + Shift + wheel changes its variation. Type over the controls or category tabs to search names and categories; Escape clears the search. Shift-drag the 2D map right/left for X variation and up/down for Y variation; the strike point stays fixed. Tap a number to type or a CC badge to assign a controller. Drag the scene to orbit; use Camera controls to zoom on touch screens.</p><p>Search names and categories in the current bell and its microphones, or toggle All slots. Teal superscripts identify the source slot. X/Y and velocity in the performance dock are local audition settings; incoming MIDI keeps its own aim.</p></details>`;
 const node=plugin.audioNode,info=visibleParameters(await node.getParameterInfo(),await node.editorRequest('presentation')),entries=knobGroups(info,pairs),abort=new AbortController();
 const on=(target,type,fn,opts={})=>target.addEventListener(type,fn,{...opts,signal:abort.signal});
 const $=selector=>root.querySelector(selector),portrait=matchMedia('(max-width:900px) and (orientation:portrait)');
 let view,keyboard,keyConfig,studio,recording,workbench,layout,values=[],category='All',selection=-1,slotSignature='',disposed=false;
 const widgets=new Map(),dockWidgets=new Map(),studioWidgets=new Map(),recordingWidgets=new Map(),workWidgets=new Map();
 const memory=cameraMemory(()=>view,()=>refresh(),portrait,on);
 const categoryIds=new Map(),categoryFilters={'FX':/\bfx\b|reverb|echo|delay|filter|compress|drive|wet|dry|chorus|flanger|phaser|limiter|equaliz|gain/i,'Model / I/O':/model|enable|output|channel|quality|physical|sympathetic|vibration|microphone/i};
 let prefs={collapsed:false,width:48,height:430,searchAll:true};
 try{const saved=JSON.parse(localStorage.getItem(preferenceKey));if(saved){prefs={collapsed:!!saved.collapsed,width:clamp(Number(saved.width)||48,30,65),height:clamp(Number(saved.height)||430,280,700),searchAll:saved.searchAll!==false};}}catch{}
 const save=()=>{try{localStorage.setItem(preferenceKey,JSON.stringify(prefs));}catch{}};
 const updateWidgets=()=>{for(const bank of [widgets,dockWidgets,studioWidgets,recordingWidgets,workWidgets])for(const [id,list]of bank)for(const w of list)w.update(values[id]);studio?.update();recording?.update();workbench?.update();};
 const set=(id,value)=>{
  const p=info[id];if(!p||!Number.isFinite(value))return;value=clamp(value,p.minValue,p.maxValue);if(p.discreteStep)value=Math.round(value);
  values[id]=value;const changes={[id]:{id,value,normalized:false}},preset=catalog.malletPresets?.[id];
  if(preset){values[preset.target]=preset.values[value];changes[preset.target]={id:preset.target,value:values[preset.target],normalized:false};}
  // Keep the native editor's capture/save actions current during the interval
  // before the audio snapshot echoes a drag, choice or typed value back.
  for(const change of Object.values(changes))view?.editor._pulso_ui_parameter(Number(change.id),change.value);
  updateWidgets();refresh();node.setParameterValues(changes).catch(options.report);
 };

 const action=(id,value=0,other=0)=>{view?.editor._pulso_ui_action(id,value,other);refresh();};
 const cc=createCCAssignment(root,{info,read:id=>view?.editor._pulso_ui_cc(Number(id))??-2,assign:async(id,number)=>{view.editor._pulso_ui_assign_cc(Number(id),number);await view.update();updateWidgets();},report:options.report});
 function knob(id,bank=widgets){id=String(id);if(!info[id])return document.createElement('span');const card=createKnob({id,depth:pairs[id],info,get:id=>values[id],set,cc,register:(id,w)=>{if(!bank.has(id))bank.set(id,[]);bank.get(id).push(w);}});card.querySelector('.knob-title').textContent=knobLabel(id);
  for(const dial of card.querySelectorAll('.dial')){
   const outer=dial.classList.contains('dial-outer'),size=outer?56:34,radius=outer?24:15.5;
   dial.querySelector('svg').setAttribute('viewBox',`0 0 ${size} ${size}`);
   for(const circle of dial.querySelectorAll('circle')){circle.setAttribute('cx',size/2);circle.setAttribute('cy',size/2);circle.setAttribute('r',radius);}
   if(outer)dial.querySelector('svg').insertAdjacentHTML('beforeend','<polygon class="variation-needle" points="28,7 26,10.5 30,10.5"/>');
  }
  return card;}
 function cancelWidgets(bank){for(const list of bank.values())for(const w of list)w.cancel();bank.clear();}
 function inExtra(id,name){
  const n=Number(id),end=catalog.studio?.modelEnd??catalog.modelStart;
  if(name==='FX')return n>=layout.parameterCount&&n<catalog.fxEnd||(catalog.panels?.recording.categories[id]||[]).some(tag=>tag.split(' ').includes('FX'));
  return n>=layout.parameterCount&&n<end&&(n>=catalog.modelStart||categoryFilters[name].test(info[id].label));
 }

 function owner(id){const native=layout?.panels?.owners[id];if(native)return native;const match=info[id]?.label.match(/^(Bell|Slot|Pickup) (\d+) /);return match?{slot:Number(match[2])-1,mic:match[1]==='Pickup'?'A/B':''}:null;}
 function knobLabel(id){const own=owner(id),label=info[id].label.replace(/^(Bell|Slot|Pickup) \d+ /,'');return own&&label.endsWith(' '+(own.slot+1))?label.slice(0,-String(own.slot+1).length-1):label;}

 function searchable(id){const own=owner(id);return !own||(own.slot<layout.count&&(prefs.searchAll||own.slot===layout.bell));}
 function matches(){
  const query=$('input[type=search]').value.trim().toLowerCase();
  if(query){const terms=query.split(/\s+/);return entries.filter(({id,depth})=>{if(catalog.retired?.includes(id)||!searchable(id))return false;const text=[info[id].label,depth?info[depth].label:'',...(categoryIds.get(id)||[])].join(' ').toLowerCase();return terms.every(term=>text.includes(term));});}
  let ids;
  if(category==='All')ids=[...new Set([...layout.groups[0],...Object.values(layout.groups).flat()])];
  else if(category==='FX'||category==='Model / I/O'){
   return entries.filter(({id})=>!catalog.retired?.includes(id)&&searchable(id)&&inExtra(id,category));
  }else ids=category==='Play'?[...layout.groups[0]]:layout.groups[groups[category]]||[];
  if(category==='Mallet')ids=[...ids,...(layout.groups[16]||[])];
  if(category==='Shell')ids=[...ids,...(layout.groups[15]||[])];
  return [...new Set(ids)].filter(id=>info[id]&&!catalog.retired?.includes(id)).map(id=>({id,depth:pairs[id]}));
 }
 function draw(){
  if(!layout)return;cancelWidgets(widgets);$('.knobs').replaceChildren();
  const query=$('input[type=search]').value.trim(),studioPage=category==='Model / I/O'&&!query;
  const recordingPage=['Microphones','Room','FX'].includes(category)&&!query,workPage=['Library','Arrange','Steps','System','Performance'].includes(category)&&!query;
  const structured=studioPage||recordingPage||workPage;
  $('.knobs').hidden=structured;studio?.setActive(studioPage);recording?.setActive(recordingPage);workbench?.setActive(workPage);root.classList.toggle('studio-active',structured);
  if(view)action(90,recordingPage?1:workPage&&category==='Steps'?2:0);
  const actions=$('.group-actions');actions.replaceChildren();if(!query&&!structured&&['Shell','Player'].includes(category)){const b=document.createElement('button');b.textContent=category==='Shell'?'Reset shell':'Hands and humanization';b.onclick=()=>category==='Shell'?action(73):choose('Player controls');actions.append(b);}
  $('.controls-heading h2').textContent=groupNames[category]||category;
  for(const button of root.querySelectorAll('[data-category]'))button.setAttribute('aria-pressed',String(button.dataset.category===category));
  const found=structured?[]:matches();
  $('.clear-search').disabled=!query;$('.search-feedback').hidden=!query;$('.search-feedback').textContent=query?(found.length?`${found.length} controls · ${prefs.searchAll?'all bells and microphones':'Bell '+(layout.bell+1)+' and its microphones'}`:'No matching controls. Try a name or category, such as FX.') : '';
  $('.search-scope').setAttribute('aria-pressed',String(prefs.searchAll));$('.search-scope').textContent=prefs.searchAll?'All slots':'Current';$('.search-scope').title=prefs.searchAll?'Search all bells and microphones':'Search the current bell and its microphones';
  const displayOwners=!!query&&prefs.searchAll||new Set(found.map(({id})=>owner(id)?.slot).filter(x=>x!==undefined)).size>1;
  for(const {id}of found){const card=knob(id),own=owner(id);if(displayOwners&&own){const title=card.querySelector('.knob-title');title.textContent=knobLabel(id);const tag=document.createElement('sup');tag.className='knob-slot';tag.textContent=String(own.slot+1)+(own.mic||'');tag.title=own.mic?'Bell '+(own.slot+1)+' · microphone '+own.mic:'Bell '+(own.slot+1);title.append(tag);}$('.knobs').append(card);}
  $('.controls-scroll').scrollTop=0;updateWidgets();
 }
 function choose(name){if(layout?.panels?.work.compact&&name!=='Performance')action(72);if(name==='Outputs'||name==='Player controls'){studio.show(name==='Outputs'?'Outputs':'Player');name='Model / I/O';}if(['Microphones','Room','FX'].includes(name))recording.show(name==='Microphones'?'Mics':name==='Room'?'Space':'Strip');if(['Library','Arrange','Steps','System','Performance'].includes(name))workbench.show(name);category=name;$('input[type=search]').value='';more.querySelector('select').value=extraGroups.includes(name)?name:'';draw();}
 const nav=$('.foundry-tabs');
 for(const name of ['All','Play','Shell','Mallet','Player','Mix','Groove','Library']){const b=document.createElement('button');b.textContent=name;b.dataset.category=name;on(b,'click',()=>choose(name));nav.append(b);}
 const more=document.createElement('label');more.className='more-groups';more.innerHTML='<span class="sr-only">More control groups</span><select aria-label="More control groups"><option value="">More</option></select>';
 for(const name of extraGroups)more.firstElementChild.nextElementSibling.add(new Option(groupNames[name]||name,name));nav.append(more);
 on(more.querySelector('select'),'change',e=>{if(e.target.value)choose(e.target.value);});
 for(const button of root.querySelectorAll('[data-group]'))on(button,'click',()=>choose(button.dataset.group));
 for(const button of root.querySelectorAll('[data-studio]'))on(button,'click',()=>{choose('Model / I/O');studio.show(button.dataset.studio);});
 for(const button of root.querySelectorAll('[data-action]'))on(button,'click',()=>action(Number(button.dataset.action),Number(button.dataset.value)||0));
 for(const button of root.querySelectorAll('[data-preset]'))on(button,'click',()=>document.getElementById(button.dataset.preset).click());
 on($('.bell-profile'),'change',e=>action(2,Number(e.target.value)));
 on($('.slots-back'),'click',()=>$('.bell-strip').scrollBy({left:-240}));on($('.slots-forward'),'click',()=>$('.bell-strip').scrollBy({left:240}));
 on($('.add-bell'),'click',()=>action(1,layout.count+1));on($('.remove-bell'),'click',()=>action(1,layout.count-1));
 on($('input[type=search]'),'input',()=>{draw();});
 const search=$('input[type=search]');
 on($('.search-scope'),'click',()=>{prefs.searchAll=!prefs.searchAll;save();draw();});
 on($('.clear-search'),'click',()=>{search.value='';draw();search.focus({preventScroll:true});});
 let searchHover=false;
 for(const area of [$('.controls-panel'),nav]){on(area,'pointerenter',()=>{searchHover=true;});on(area,'pointerleave',()=>{searchHover=false;});}
 // Capture before the performance keyboard, but never steal editing or IME.
 on(document,'keydown',e=>{
  if(e.defaultPrevented||e.isComposing||root.querySelector('dialog[open]'))return;
  const editing=e.target.closest?.('input,textarea,select,[contenteditable=true]');
  if(e.key==='Escape'&&d('.aim-settings').open)return;
  if(e.key==='Escape'&&(e.target===search||searchHover||search.value)&&(!editing||e.target===search)){e.preventDefault();search.value='';draw();return;}
  if(!searchHover||editing||e.ctrlKey||e.altKey||e.metaKey||e.key.length!==1)return;
  e.preventDefault();search.focus({preventScroll:true});search.value+=e.key;draw();
 },{capture:true});
 on(root,'wheel',e=>{
  const card=e.target.closest?.('.knob');if(!card||card.classList.contains('control-inactive')||!e.ctrlKey||e.deltaY===0||root.querySelector('dialog[open]'))return;
  e.preventDefault();const id=e.shiftKey?pairs[card.dataset.base]:card.dataset.base,p=info[id];if(!p)return;
  const step=p.discreteStep||(p.maxValue-p.minValue)/100;
  set(id,(values[id]??p.defaultValue)-Math.sign(e.deltaY)*step);
 },{passive:false});

 // Move the same performance dock between layouts; never remount the engine.
 const dock=document.createElement('section');dock.className='gesture-dock';dock.setAttribute('aria-label','Selected bell performance');
 dock.innerHTML=`<div class="dock-modes">${[['Front',1],['Bend',3],['Side',2]].map(([name,face])=>`<button data-face="${face}" aria-label="${name}" title="${name}">${icon(name)}</button>`).join('')}<button class="strike" aria-label="Strike" title="Strike">${icon('Strike')}</button></div><div class="gesture-knobs"></div><div class="aim-control"><div class="aim-heading"><label>Audition surface <select class="aim-face" tabindex="-1" aria-hidden="true"><option value="1">Front</option><option value="3">Bend</option><option value="2">Side</option></select></label></div><div class="aim-pad" tabindex="0" role="group" aria-label="Strike position. Drag to move; Shift-drag adjusts X/Y variation. Arrow keys move, Shift for larger steps."><div class="aim-variation"></div><div class="aim-point"></div></div><div class="aim-values"><label>X <input class="aim-x" type="number" min="0" max="127" aria-label="Strike X"></label><label>Y <input class="aim-y" type="number" min="0" max="127" aria-label="Strike Y"></label><select class="aim-shape" aria-label="Variation area shape" tabindex="-1" aria-hidden="true"><option value="0">Ellipse</option><option value="1">Rectangle</option></select></div><details class="aim-settings"><summary>Position variation</summary><div class="variation-popover" role="dialog" aria-label="Position variation"><header><strong>Position variation</strong><button class="close-variation" aria-label="Close position variation">×</button></header><div class="aim-depths"></div></div></details><div class="shape-buttons"><button data-shape="0" aria-label="Ellipse shape" title="Ellipse shape">${icon('Ellipse shape')}</button><button data-shape="1" aria-label="Rectangle shape" title="Rectangle shape">${icon('Rectangle shape')}</button><button class="variation-settings" aria-label="Position variation" title="Position variation">${icon('Crosshair shape')}</button></div></div>`;
 const d=selector=>dock.querySelector(selector);
 const shapeColumn=d('.shape-buttons');dock.prepend(shapeColumn);
 const shapeView=document.createElement('button');shapeView.className='surface-shape';shapeView.setAttribute('aria-label','Show actual audition surface');shapeView.setAttribute('aria-pressed','false');shapeView.title='Show actual hitting surface';shapeView.innerHTML='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8"><path d="M8 3h8l5 18H3Z"/><path d="M12 6v12M7 15h10" stroke-dasharray="2 2"/></svg>';shapeColumn.append(shapeView);
 let shapedAim=false;
 const dockSize=new ResizeObserver(()=>{const height=d('.aim-pad').getBoundingClientRect().height;if(height>0)dock.style.setProperty('--aim-height',height+'px');});dockSize.observe(d('.aim-pad'));abort.signal.addEventListener('abort',()=>dockSize.disconnect(),{once:true});
 d('.aim-pad').insertAdjacentHTML('afterbegin','<svg class="aim-surface" viewBox="0 0 254 254" preserveAspectRatio="none" aria-hidden="true"><polygon class="aim-outline"/><path class="aim-grid"/><path class="aim-spread"/></svg>');
 const surfaceSpan=y=>{const data=layout.surfaceMap;if(!data)return 1;let i=0;while(i<5&&y<data.rows[i+1])i++;const t=(data.rows[i]-clamp(y,0,1))/(data.rows[i]-data.rows[i+1]);return data.spans[i]+(data.spans[i+1]-data.spans[i])*t;};
 const surfacePoint=(x,y)=>{y=clamp(y,0,1);return [254*(.5+(clamp(x,0,1)-.5)*(shapedAim?surfaceSpan(y):1)),254*(1-y)];};
 on(shapeView,'click',()=>{shapedAim=!shapedAim;shapeView.setAttribute('aria-pressed',String(shapedAim));updateDock();});

 for(const b of dock.querySelectorAll('[data-face]'))on(b,'click',()=>action(6,Number(b.dataset.face)));
 for(const b of dock.querySelectorAll('[data-shape]'))on(b,'click',()=>set(String(layout.shape),Number(b.dataset.shape)));
 const variationButton=d('.variation-settings');variationButton.setAttribute('aria-expanded','false');
 function closeVariation(focus=false){d('.aim-settings').open=false;variationButton.setAttribute('aria-expanded','false');if(focus)variationButton.focus({preventScroll:true});}
 on(variationButton,'click',()=>{
  if(d('.aim-settings').open){closeVariation();return;}
  d('.aim-settings').open=true;variationButton.setAttribute('aria-expanded','true');
  const pop=d('.variation-popover'),anchor=variationButton.getBoundingClientRect(),r=pop.getBoundingClientRect();
  pop.style.left=clamp(anchor.right-r.width,8,Math.max(8,innerWidth-r.width-8))+'px';pop.style.top=clamp(anchor.top-r.height-8,8,Math.max(8,innerHeight-r.height-8))+'px';d('.close-variation').focus({preventScroll:true});
 });
 on(d('.close-variation'),'click',()=>closeVariation(true));
 on(document,'pointerdown',e=>{if(d('.aim-settings').open&&!e.target.closest('dialog')&&!d('.variation-popover').contains(e.target)&&!variationButton.contains(e.target))closeVariation();},{capture:true});
 on(document,'keydown',e=>{if(e.key==='Escape'&&d('.aim-settings').open&&!root.querySelector('dialog[open]')){e.preventDefault();closeVariation(true);}},{capture:true});
 on(window,'resize',()=>closeVariation());
 // Camera and keyboard utility menus also dismiss on outside click / Escape.
 for(const details of root.querySelectorAll('.camera-settings,.piano-bar details')){
  on(document,'pointerdown',e=>{if(details.open&&!details.contains(e.target))details.open=false;});
  on(details,'keydown',e=>{if(e.key==='Escape'){e.preventDefault();details.open=false;details.querySelector('summary').focus();}});
 }
 function placeDock(){(portrait.matches?$('.portrait-dock-host'):$('.landscape-dock-host')).append(dock);}
 function buildDock(){
  cancelWidgets(dockWidgets);d('.gesture-knobs').replaceChildren();
  d('.aim-depths').replaceChildren();
  for(const [title,id]of [['X variation',layout.xDepth],['Y variation',layout.yDepth],['Velocity variation',layout.velocityDepth]]){
   const card=knob(id,dockWidgets);card.querySelector('.knob-title').textContent=title;d('.aim-depths').append(card);
  }
 }
 function updateDock(){
  for(const b of dock.querySelectorAll('[data-face]'))b.setAttribute('aria-pressed',String(Number(b.dataset.face)===layout.face));
  for(const b of dock.querySelectorAll('[data-shape]'))b.setAttribute('aria-pressed',String(Number(b.dataset.shape)===Number(values[layout.shape]||0)));
  for(const [selector,value]of [['.aim-x',layout.x],['.aim-y',layout.y],['.aim-face',layout.face],['.aim-shape',values[layout.shape]??0],['.gesture-name',values[layout.gesture]??0]]){const el=d(selector);if(el&&document.activeElement!==el)el.value=value;}
  if(document.activeElement!==$('.velocity'))$('.velocity').value=layout.velocity;
  const point=surfacePoint(layout.x/127,layout.y/127);d('.aim-point').style.left=`${point[0]/254*100}%`;d('.aim-point').style.top=`${point[1]/254*100}%`;
  const ys=layout.surfaceMap?.rows||[1,0],outline=[...ys.map(y=>surfacePoint(0,y)),...ys.slice().reverse().map(y=>surfacePoint(1,y))];d('.aim-outline').setAttribute('points',outline.map(p=>p.join(',')).join(' '));
  const grid=[];for(let i=1;i<4;i++){grid.push('M'+surfacePoint(0,i/4)+'L'+surfacePoint(1,i/4));grid.push(ys.map((y,j)=>(j?'L':'M')+surfacePoint(i/4,y)).join(''));}d('.aim-grid').setAttribute('d',grid.join(''));
  const variation=[];for(let i=0;i<=64;i++){const t=i*Math.PI/32;let x=Math.cos(t),y=Math.sin(t);if(Number(values[layout.shape])){const n=Math.max(Math.abs(x),Math.abs(y));x/=n;y/=n;}variation.push((i?'L':'M')+surfacePoint(layout.x/127+x*(values[layout.xDepth]||0)/100,layout.y/127+y*(values[layout.yDepth]||0)/100));}d('.aim-spread').setAttribute('d',variation.join('')+'Z');
  d('.aim-pad').classList.toggle('surface-shaped',shapedAim);
  d('.aim-pad').setAttribute('aria-label',`Strike position X ${layout.x}, Y ${layout.y}. Drag to move; Shift-drag adjusts X/Y variation. Arrow keys move; Shift moves faster.`);
 }
 on(d('.aim-face'),'change',e=>action(6,Number(e.target.value)));on(d('.aim-shape'),'change',e=>set(String(layout.shape),Number(e.target.value)));
 for(const selector of ['.aim-x','.aim-y'])on(d(selector),'change',()=>action(4,Number(d('.aim-x').value),Number(d('.aim-y').value)));
 on($('.velocity'),'change',e=>action(5,Number(e.target.value)));on(d('.strike'),'click',e=>action(7,Number(e.shiftKey)));
 let aimPointer=null;
 const endAim=()=>{aimPointer=null;d('.aim-pad').classList.remove('adjusting-variation');};
 const moveAim=e=>{
  const drag=aimPointer;
  if(drag?.variation){
   // Latch the modifier and parameter IDs for the whole gesture, like the knobs.
   set(drag.xId,drag.x+(e.clientX-drag.startX)/drag.width*100);
   set(drag.yId,drag.y+(drag.startY-e.clientY)/drag.height*100);
   updateDock();
  }else{const r=d('.aim-pad').getBoundingClientRect(),y=clamp(1-(e.clientY-r.top)/r.height,0,1),x=clamp(.5+((e.clientX-r.left)/r.width-.5)/(shapedAim?surfaceSpan(y):1),0,1);action(4,x*127,y*127);}
 };
 on(d('.aim-pad'),'contextmenu',e=>{e.preventDefault();action(7);});
 on(d('.aim-pad'),'pointerdown',e=>{
  if(e.button||aimPointer!==null)return;e.preventDefault();
  const r=d('.aim-pad').getBoundingClientRect();
  aimPointer={id:e.pointerId,variation:e.shiftKey,startX:e.clientX,startY:e.clientY,width:r.width,height:r.height,xId:String(layout.xDepth),yId:String(layout.yDepth),x:values[layout.xDepth]||0,y:values[layout.yDepth]||0};
  d('.aim-pad').classList.toggle('adjusting-variation',e.shiftKey);d('.aim-pad').setPointerCapture(e.pointerId);d('.aim-pad').focus({preventScroll:true});
  if(!e.shiftKey)moveAim(e);
 });
 on(d('.aim-pad'),'pointermove',e=>{if(e.pointerId===aimPointer?.id)moveAim(e);});
 for(const type of ['pointerup','pointercancel','lostpointercapture'])on(d('.aim-pad'),type,endAim);
 on(d('.aim-pad'),'keydown',e=>{if(!['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(e.key))return;e.preventDefault();const step=e.shiftKey?8:1;action(4,layout.x+(e.key==='ArrowRight'?step:e.key==='ArrowLeft'?-step:0),layout.y+(e.key==='ArrowUp'?step:e.key==='ArrowDown'?-step:0));});

 let catalog={};
 function receive(next){
  layout=next;memory.observe(next);keyConfig?.update(next);studio?.update(next.studio,next.bell,next.count);recording?.update(next.panels?.recording,next.bell);workbench?.update(next.panels?.work,next.bell,next.count);
  if(next.panels?.work){const state=next.panels.work;$('.learn-banner').hidden=state.learn===-1;$('.learn-banner span').textContent=state.learn===-2?'Choose a knob to assign its MIDI controller.':'Move a MIDI controller to finish the assignment.';}
  if(next.panels?.work&&root.classList.contains('custom-key-height'))root.style.setProperty('--piano-height',next.panels.work.keyHeight+'px');
  if(next.profiles){catalog=next;for(const p of next.profiles)$('.bell-profile').add(new Option(p.name,p.id));
   const tag=(id,name)=>{if(!categoryIds.has(id))categoryIds.set(id,new Set());categoryIds.get(id).add(name);};
   for(const [name,page]of Object.entries(groups))if(page!==null)for(const id of next.categoryIds[page]||[]){tag(id,name);if(groupNames[name])tag(id,groupNames[name]);}
   for(const [id,names]of Object.entries(next.panels?.recording.categories||{}))for(const name of names)tag(id,name);
   for(const [page,name]of [[15,'Shell'],[16,'Mallet']])for(const id of next.categoryIds[page]||[])tag(id,name);
   const sections={Bodies:['radiation','sympathy','persistence','damper','rest_part','rest_x','rest_y','pressure'],Player:['hands','alternate','humanize','profiles','style','left_power','right_power','left_scatter','right_scatter','left_touch','right_touch'],Outputs:['custom_ir','route','independent_out'],Inspect:['analyzer','modes','mode']};
   for(const [name,keys]of Object.entries(sections))for(const key of keys){const f=next.studio?.fields[key];if(f)tag(f.id,name);}
   for(const {id,depth}of entries){for(const name of Object.keys(categoryFilters))if(inExtra(id,name))tag(id,name);if(depth)for(const name of categoryIds.get(depth)||[])tag(id,name);}
  }
  const signature=JSON.stringify([next.bell,next.slots]);
  if(signature!==slotSignature){slotSignature=signature;const strip=$('.bell-strip');strip.replaceChildren();
   for(let i=0;i<Math.min(next.max,next.count+2);i++){const b=document.createElement('button'),slot=next.slots[i];b.className='bell-slot';b.setAttribute('aria-pressed',String(i===next.bell));b.setAttribute('aria-label',slot?`Select bell ${i+1}: ${slot.name}`:`Add bell ${i+1}`);const n=document.createElement('span');n.textContent=String(i+1).padStart(2,'0');const code=document.createElement('strong');code.textContent=slot?slot.code:'+';b.append(n,code);b.onclick=()=>action(0,i);strip.append(b);}const selected=strip.children[next.bell];if(selected){const x=selected.offsetLeft-strip.offsetLeft;strip.scrollLeft=clamp(strip.scrollLeft,x+selected.offsetWidth-strip.clientWidth,x);}
  }
  $('.bell-count output').textContent=next.count;$('.remove-bell').disabled=next.count===1;$('.add-bell').disabled=next.count===next.max;
  if(document.activeElement!==$('.bell-profile'))$('.bell-profile').value=next.profile;
  $('.selected-bell').textContent=`BELL ${next.bell+1}`;$('.stage-caption').textContent=`BELL ${next.bell+1} ACTIVE`;
  $('.focus-bell').setAttribute('aria-label',next.rack?'Focus bell':'Show rack');$('.focus-bell').title=next.rack?'Focus bell':'Show rack';$('.focus-bell').setAttribute('aria-pressed',String(!next.rack));$('.resonance').setAttribute('aria-pressed',String(next.view===2));$('.vibration').setAttribute('aria-pressed',String(next.vibration));
  if(selection!==next.bell){selection=next.bell;buildDock();draw();}updateDock();
 }
 const refresh=()=>view?.editor._pulso_ui_layout(0);
 studio=mountStudio($('.studio-panel'),{info,get:id=>values[id],set,knob:id=>knob(id,studioWidgets),clearKnobs:()=>cancelWidgets(studioWidgets),action,choose,request:(...args)=>node.editorRequest(...args),refresh:()=>view.update(),report:options.report||console.error});
 on($('.cancel-learn'),'click',()=>action(70,0));
 const panelOptions=bank=>({info,get:id=>values[id],set,knob:id=>knob(id,bank),clearKnobs:()=>cancelWidgets(bank),action,choose,editor:()=>view.editor,report:options.report||console.error});
 recording=mountRecording($('.recording-panel'),panelOptions(recordingWidgets));
 workbench=mountWorkbench($('.workbench-panel'),panelOptions(workWidgets));
 on($('.workbench-panel'),'click',e=>{if(e.target.closest('.work-height'))root.classList.add('custom-key-height');});
 on($('.controls-panel'),'pointerdown',e=>{const card=e.target.closest('.knob');if(!card||layout?.panels?.work.learn!==-2)return;const id=Number(e.target.closest('[data-parameter]')?.dataset.parameter||card.dataset.base);if(!Number.isFinite(id)||view.editor._pulso_ui_cc(id)===-2)return;e.preventDefault();e.stopImmediatePropagation();action(71,id);},{capture:true});
 view=await mountNativeEditor(plugin,$('canvas'),{...options,sceneOnly:true,onLayout:receive,onSnapshot:snapshot=>{values=snapshot;refresh();updateWidgets();keyboard?.update();},onMidi:(s,k,v)=>{keyboard?.midi(s,k,v);options.onMidi?.(s,k,v);}});
 view.editor._pulso_ui_layout(1);memory.start();placeDock();keyboard=mountPiano(root,view,plugin.descriptor.name,{configureOnKey:true});keyConfig=mountKeyConfig(root,view,action,on,()=>keyboard.release());refresh();
 // Cover the stage without stretching the native projection. The visible crop
 // still maps through the full canvas rectangle to the native picker.
 const sceneSize=new ResizeObserver(()=>{const area=$('.stage-canvas'),canvas=$('canvas'),ratio=view.editor._pulso_ui_scene_width()/view.editor._pulso_ui_scene_height()||604/376;canvas.style.width=Math.max(0,Math.max(area.clientWidth,area.clientHeight*ratio))+'px';});
 sceneSize.observe($('.stage-canvas'));
 function applyLayout(){root.classList.toggle('stage-collapsed',prefs.collapsed);root.style.setProperty('--stage-width',`${prefs.width}%`);root.style.setProperty('--workspace-height',`${prefs.height}px`);$('.width-divider').setAttribute('aria-valuenow',Math.round(prefs.width));$('.height-divider').setAttribute('aria-valuenow',Math.round(prefs.height));view.setSceneVisible(!prefs.collapsed);placeDock();draw();}
 $('.stage-panel').open=!prefs.collapsed;applyLayout();
 on($('.stage-panel'),'toggle',()=>{const collapsed=!$('.stage-panel').open;if(collapsed===prefs.collapsed)return;prefs.collapsed=collapsed;applyLayout();save();});
 on($('.stage-restore'),'click',()=>{$('.stage-panel').open=true;});
 on(portrait,'change',()=>{placeDock();draw();});
 function splitter(selector,key,min,max,step,position){const el=$(selector);let pointer=null,start=0,value=0;
  const change=next=>{prefs[key]=clamp(next,min,max);root.style.setProperty(key==='width'?'--stage-width':'--workspace-height',prefs[key]+(key==='width'?'%':'px'));el.setAttribute('aria-valuenow',Math.round(prefs[key]));};
  on(el,'pointerdown',e=>{if(e.button||pointer!==null)return;e.preventDefault();pointer=e.pointerId;start=position(e);value=prefs[key];el.setPointerCapture(pointer);});
  on(el,'pointermove',e=>{if(pointer===e.pointerId)change(value+position(e)-start);});
  for(const type of ['pointerup','pointercancel','lostpointercapture'])on(el,type,()=>{pointer=null;save();});
  on(el,'keydown',e=>{if(['ArrowLeft','ArrowUp','ArrowRight','ArrowDown','Home','End'].includes(e.key)){e.preventDefault();change(e.key==='Home'?min:e.key==='End'?max:prefs[key]+(['ArrowRight','ArrowDown'].includes(e.key)?step:-step));save();}});
 }
 splitter('.width-divider','width',30,65,2,e=>e.clientX/$('.foundry-workspace').clientWidth*100);splitter('.height-divider','height',280,700,20,e=>e.clientY);
 for(const button of root.querySelectorAll('[data-orbit],[data-zoom]'))on(button,'click',()=>{const e=view.editor,scale=view.logicalWidth/1120,x=(e._pulso_ui_scene_x()+e._pulso_ui_scene_width()/2)*scale,y=(e._pulso_ui_scene_y()+e._pulso_ui_scene_height()/2)*scale;if(button.dataset.orbit){e._pulso_ui_mouse(x,y,3,1,0);e._pulso_ui_motion(x+Number(button.dataset.orbit),y,0);e._pulso_ui_mouse(x+Number(button.dataset.orbit),y,3,0,0);}else e._pulso_ui_scroll(x,y,0,Number(button.dataset.zoom),0);});
 on(window,'blur',()=>{endAim();keyboard.release();for(const bank of [widgets,dockWidgets,studioWidgets,recordingWidgets,workWidgets])for(const list of bank.values())for(const w of list)w.cancel();});
 return {...view,releasePerformance(){view.releaseKeyboard();keyboard.release();},dispose(){if(disposed)return;disposed=true;memory.dispose();keyConfig.dispose();studio.dispose();recording.dispose();workbench.dispose();sceneSize.disconnect();keyboard.dispose();abort.abort();view.dispose();stylesheet.remove();document.body.classList.remove('foundry-html');root.classList.remove('foundry-instrument','stage-collapsed','studio-active','custom-key-height');root.style.removeProperty('--piano-height');root.style.removeProperty('--stage-width');root.style.removeProperty('--workspace-height');root.replaceChildren();}};
}
