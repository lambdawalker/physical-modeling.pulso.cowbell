// SPDX-License-Identifier: MIT
import {workspaceMarkup,slotBankMarkup,mountInstrumentLayout,loadInstrumentLayoutStyles} from './instrument-layout.js';
import {mountNativeEditor} from './native-editor.js';
import {mountPiano} from './piano.js';
import {createCCAssignment} from './cc-assignment.js';
import {createKnob,knobGroups} from './knob.js';
import pairs from './knob-pairs.js';
import {icon} from './product-icons.js';
import {mountSurfacePad} from './surface-pad.js';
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
 const releaseLayoutStyles=await loadInstrumentLayoutStyles();
 root.classList.add('foundry-instrument');document.body.classList.add('foundry-html');
 root.innerHTML=`
 <header class="instrument-header">
  <div class="foundry-wordmark" aria-hidden="true">FOUNDRY ${icon('brand')}</div>
  <div class="profile-picker"><button data-action="3" data-value="-1" aria-label="Previous bell profile">${icon('chevron_left')}</button><label><span class="sr-only">Bell profile</span><select class="bell-profile"></select></label><button data-action="3" data-value="1" aria-label="Next bell profile">${icon('chevron_right')}</button></div>
  <div class="bell-count"><button class="remove-bell" aria-label="Remove last bell">−</button><output aria-label="Bell count"></output><button class="add-bell" aria-label="Add bell">+</button></div>
 ${slotBankMarkup({noun:'bell',plural:'Bells'})}
 </header>
 ${workspaceMarkup({
  modes:`<button class="vibration" data-action="10" aria-label="Vibration preview" title="Vibration preview" aria-pressed="false">${icon('graphic_eq')}</button><button class="resonance" data-action="11" aria-label="Resonance preview" title="Resonance preview" aria-pressed="false">${icon('Resonance View')}</button>`,
  actions:`<button data-group="Microphones">${icon('mic')}Mic</button><button data-group="FX">${icon('tune')}FX</button><button data-studio="Bodies">${icon('model')}Model</button><button data-studio="Outputs">${icon('cable')}I/O</button>`,
  tools:`<button class="focus-bell" data-action="8" aria-label="Focus bell" title="Focus bell">${icon('center_focus_strong')}</button><button data-action="9" aria-label="Reset view" title="Reset view">${icon('restart_alt')}</button>`,
  camera:`<button data-orbit="-40">Orbit left</button><button data-orbit="40">Orbit right</button><button data-zoom="1">Zoom in</button><button data-zoom="-1">Zoom out</button>`,
  heading:`<h2>All</h2><span class="breadcrumb-divider">/</span><span class="selected-bell">BELL 1</span><span class="breadcrumb-divider">/</span><span class="channel-label">CH 1</span><label class="search-label"><span class="sr-only">Find a parameter</span>${icon('search')}<input type="search" placeholder="Search knobs…" aria-label="Find a parameter" aria-describedby="search-feedback"></label><button class="search-scope" aria-label="Search all slots" aria-pressed="true" title="Search all bells and microphones">All slots</button><button class="clear-search" aria-label="Clear knob search" title="Clear search (Esc)" disabled>×</button>`,
  content:`<div class="learn-banner" hidden><span role="status"></span><button class="cancel-learn">Cancel MIDI learn</button></div><p id="search-feedback" class="search-feedback" role="status" hidden></p><div class="knobs"></div><section class="studio-panel" aria-label="Studio" hidden></section><section class="studio-panel recording-panel" aria-label="Mic and FX" hidden></section><section class="studio-panel workbench-panel library-panel" aria-label="Instrument tools" hidden></section><div class="group-actions"></div>`,
  caption:'BELL 1 ACTIVE',hint:'Drag to orbit · wheel to zoom'
 })}
 <nav class="foundry-tabs" aria-label="Control groups"></nav>
 <div class="foundry-performance"><div class="landscape-dock-host"></div><section class="piano-dock" aria-label="Performance keyboard"><div class="piano-bar"><button class="octave-down" aria-label="Previous octave">− Octave</button><span class="keyboard-hint">Ctrl-click key to edit · touch: hold</span><button class="octave-up" aria-label="Next octave">+ Octave</button><details><summary>Keyboard settings</summary><div class="piano-tools"><label>First MIDI note <input class="first-note" type="number" min="0" max="127" value="54"></label><label>Velocity <input class="velocity" type="number" min="1" max="127" value="112"></label></div></details></div><div class="piano" aria-label="Piano keyboard"></div></section></div>
 <details class="experimental"><summary>Playing tips</summary><p>Amber center: value. Teal ring: variation. Shift-drag the center to change variation. Ctrl + wheel changes a knob; Ctrl + Shift + wheel changes its variation. Type over the controls or category tabs to search names and categories; Escape clears the search. Shift-drag the 2D map right/left for X variation and up/down for Y variation; the strike point stays fixed. Tap a number to type or a CC badge to assign a controller. Drag the scene to orbit; use Camera controls to zoom on touch screens.</p><p>Search names and categories in the current bell and its microphones, or toggle All slots. Teal superscripts identify the source slot. X/Y and velocity in the performance dock are local audition settings; incoming MIDI keeps its own aim.</p></details>`;
 const node=plugin.audioNode,info=visibleParameters(await node.getParameterInfo(),await node.editorRequest('presentation')),entries=knobGroups(info,pairs),abort=new AbortController();
 const on=(target,type,fn,opts={})=>target.addEventListener(type,fn,{...opts,signal:abort.signal});
 const $=selector=>root.querySelector(selector),portrait=matchMedia('(max-width:900px) and (orientation:portrait)');
 let view,keyboard,keyConfig,studio,recording,workbench,layout,values=[],category='All',selection=-1,workspace,disposed=false;
 const widgets=new Map(),dockWidgets=new Map(),studioWidgets=new Map(),recordingWidgets=new Map(),workWidgets=new Map();
 const memory=cameraMemory(()=>view,()=>refresh(),portrait,on);
 const categoryIds=new Map(),categoryFilters={'FX':/\bfx\b|reverb|echo|delay|filter|compress|drive|wet|dry|chorus|flanger|phaser|limiter|equaliz|gain/i,'Model / I/O':/model|enable|output|channel|quality|physical|sympathetic|vibration|microphone/i};
 let prefs={searchAll:true};
 try{const saved=JSON.parse(localStorage.getItem(preferenceKey));if(saved){prefs.searchAll=saved.searchAll!==false;}}catch{}
 const save=()=>{try{const saved=JSON.parse(localStorage.getItem(preferenceKey))||{};localStorage.setItem(preferenceKey,JSON.stringify({...saved,searchAll:prefs.searchAll}));}catch{}};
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
  if(e.key==='Escape'&&!dock.querySelector('.surface-popover').hidden)return;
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
 dock.innerHTML='<div class="main-surface"></div>';
 const aim=mountSurfacePad(dock.firstElementChild,{get:()=>({x:layout?.x,y:layout?.y,face:layout?.face,surfaces:layout?.surfaces||[],spreadX:layout?.spreadX||0,spreadY:layout?.spreadY||0,rotation:layout?.rotation||0,variationShape:layout?.variationShape||0}),position:(x,y)=>action(4,x,y),surface:id=>action(6,id),variation:(x,y)=>action(15,x,y),rotation:v=>action(16,v),variationShape:v=>action(17,v),audition:()=>action(7)});
 function placeDock(){workspace?.placePerformanceDock(dock);}
 function buildDock(){aim.update();}
 function updateDock(){aim.update();if(document.activeElement!==$('.velocity'))$('.velocity').value=layout.velocity;}
 on($('.velocity'),'change',e=>action(5,Number(e.target.value)));
 for(const details of root.querySelectorAll('.piano-bar details')){
  on(document,'pointerdown',e=>{if(details.open&&!details.contains(e.target))details.open=false;});
  on(details,'keydown',e=>{if(e.key==='Escape'){e.preventDefault();details.open=false;details.querySelector('summary').focus();}});
 }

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
  workspace?.updateSlots({slots:next.slots,count:next.count,max:next.max,selected:next.bell,noun:'bell',onSelect:i=>action(0,i)});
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
 workspace=mountInstrumentLayout(root,{storageKey:'foundry-instrument-layout-v1',legacyKeys:[preferenceKey],onVisibilityChange:visible=>view?.setSceneVisible(visible),onResize:fitScene});
 placeDock();
 view=await mountNativeEditor(plugin,$('canvas'),{...options,sceneOnly:true,onLayout:receive,onSnapshot:snapshot=>{values=snapshot;refresh();updateWidgets();keyboard?.update();},onMidi:(s,k,v)=>{keyboard?.midi(s,k,v);options.onMidi?.(s,k,v);}});
 view.editor._pulso_ui_layout(1);memory.start();placeDock();keyboard=mountPiano(root,view,plugin.descriptor.name,{configureOnKey:true});keyConfig=mountKeyConfig(root,view,action,on,()=>keyboard.release());refresh();
 // Cover the stage without stretching the native projection. The visible crop
 // still maps through the full canvas rectangle to the native picker.
 function fitScene(){if(!view)return;const area=$('.stage-canvas'),canvas=$('canvas'),ratio=view.editor._pulso_ui_scene_width()/view.editor._pulso_ui_scene_height()||604/376;canvas.style.width=Math.max(0,Math.max(area.clientWidth,area.clientHeight*ratio))+'px';}
 fitScene();view.setSceneVisible(!root.classList.contains('stage-collapsed'));
 on(portrait,'change',()=>{draw();fitScene();});
 for(const button of root.querySelectorAll('[data-orbit],[data-zoom]'))on(button,'click',()=>{const e=view.editor,scale=view.logicalWidth/1120,x=(e._pulso_ui_scene_x()+e._pulso_ui_scene_width()/2)*scale,y=(e._pulso_ui_scene_y()+e._pulso_ui_scene_height()/2)*scale;if(button.dataset.orbit){e._pulso_ui_mouse(x,y,3,1,0);e._pulso_ui_motion(x+Number(button.dataset.orbit),y,0);e._pulso_ui_mouse(x+Number(button.dataset.orbit),y,3,0,0);}else e._pulso_ui_scroll(x,y,0,Number(button.dataset.zoom),0);});
 on(window,'blur',()=>{keyboard.release();for(const bank of [widgets,dockWidgets,studioWidgets,recordingWidgets,workWidgets])for(const list of bank.values())for(const w of list)w.cancel();});
 return {...view,releasePerformance(){view.releaseKeyboard();keyboard.release();},dispose(){if(disposed)return;disposed=true;memory.dispose();aim.dispose();keyConfig.dispose();studio.dispose();recording.dispose();workbench.dispose();workspace.dispose();keyboard.dispose();abort.abort();view.dispose();releaseLayoutStyles();stylesheet.remove();document.body.classList.remove('foundry-html');root.classList.remove('foundry-instrument','stage-collapsed','studio-active','custom-key-height');root.style.removeProperty('--piano-height');root.replaceChildren();}};
}
