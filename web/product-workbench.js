// SPDX-License-Identifier: MIT
import {panelUI,downloadFile,syncFiles} from './product-panel-ui.js';
import {createKnob} from './knob.js';
export function mountWorkbench(host,options){
 const {get,set,action,choose,editor,report}=options,ui=panelUI(host,options),{el,on,button,row,note,select,dial}=ui;
 let data,slot=0,count=0,active=false,section='Library',stamp='',stepWidgets=[],busy=false,fileMessage='';
 const $=q=>host.querySelector(q),path=(fit=false)=>`${editor().ENV.HOME}/.foundry/${fit?'fit':'kit'}${data.slot}.txt`;
 const arrangeControl=id=>data.choices[id]?select(data.choices[id].label,data.choices[id].choices,()=>get(id),n=>set(id,n)):dial({id});
 const status=text=>{const s=$('.work-status');if(s)s.textContent=text;};
 function midi(live=false){action(62,live?1:0);downloadFile(editor().foundryDownload,`foundry-${live?'take':'groove'}.mid`,'audio/midi');}
 async function persist(fn){if(busy)return;fileMessage='';busy=true;try{await fn();await syncFiles(editor());}catch(e){report(e);fileMessage=e.message;status(fileMessage);}finally{busy=false;}}
 function confirm(label,fn){const line=$('.work-confirm');line.replaceChildren(el('span','',label),button('Confirm',()=>{line.hidden=true;fn();}),button('Cancel',()=>line.hidden=true));line.hidden=false;line.querySelector('button').focus();}
 async function importKit(file,fit){if(!file)return;await persist(async()=>{
  if(file.size>2097152)throw Error('Choose a kit or measured-mode file smaller than 2 MiB.');const fs=editor().FS,p=path(fit);fs.mkdirTree(`${editor().ENV.HOME}/.foundry`);const prior=fs.analyzePath(p).exists?fs.readFile(p):null;fs.writeFile(p,new Uint8Array(await file.arrayBuffer()));action(61,fit?3:2);
  if(data.message!==(fit?'Measured modes loaded':'Kit loaded')){if(prior)fs.writeFile(p,prior);else fs.unlink(p);throw Error(data.message);}
 });}
 function upload(label,fit){const input=el('input');input.type='file';input.accept='.txt';input.hidden=true;input.setAttribute('aria-label',label);on(input,'change',()=>{const file=input.files[0];input.value='';if(file)confirm(fit?'Apply shared measured modes?':'Replace the current kit with this file?',()=>importKit(file,fit));});const r=row();r.append(button(label,()=>input.click()),input);return r;}
 function numberKnob(label,key,min,max,unit,fn){
  const id='step-'+key,info={[id]:{id,label,minValue:min,maxValue:max,defaultValue:min,discreteStep:1,units:unit}};
  const card=createKnob({id,info,get:()=>data.cells?.[data.cell]?.[key]??min,set:(_,n)=>fn(n),register:(_,w)=>stepWidgets.push([key,w])});
  on(card,'wheel',e=>{if(!e.ctrlKey||e.deltaY===0)return;e.preventDefault();e.stopPropagation();if(!e.shiftKey)fn((data.cells?.[data.cell]?.[key]??min)-Math.sign(e.deltaY));},{passive:false});
  return card;
 }

 function render(){
  for(const [,w]of stepWidgets)w.cancel();stepWidgets=[];ui.reset();if(!active||!data)return;stamp=`${section}:${slot}:${count}:${Math.floor(slot/4)}`;on(host,'click',()=>{fileMessage='';},{capture:true});
  const header=el('header','studio-header');header.append(el('h2','',section.toUpperCase()),button('Close',()=>choose('All')));host.append(header);
  if(section==='Arrange'||section==='Steps')host.append(ui.tabs(['Arrange','Steps'],section==='Arrange'?0:1,n=>choose(n?'Steps':'Arrange'),'Sequencer panels'));
  const content=el('div','studio-content');host.append(content);
  const warning=el('div','work-confirm');warning.hidden=true;warning.setAttribute('role','alert');content.append(warning);
  if(section==='Library'){
   content.append(el('h3','','Native kit slots'),select('Kit slot',Array.from({length:8},(_,i)=>[i+1,`Slot ${i+1}`]),()=>data.slot,n=>action(60,n)));
   const tools=row();tools.append(button('Save kit',()=>persist(()=>action(61,1))),button('Load kit',()=>confirm('Replace the current kit from this slot?',()=>action(61,2))),button('Export kit',()=>persist(()=>{action(61,1);if(data.message!=='Kit saved')throw Error(data.message);downloadFile(editor().FS.readFile(path()),`kit${data.slot}.txt`,'text/plain');})));content.append(tools,upload('Import native kit',false),note('Native kit files include bells, execution profiles, mappings and steps. Recording FX have their own presets in Mic + FX / Compare.'));
   const calibration=el('section','work-section');calibration.append(el('h3','','Measured modes'),upload('Import measured modes',true),button('Use factory modes on this bell',()=>action(61,4)),note('Measured-mode files use the native shared calibration format. Factory modes only changes the selected bell.'));content.append(calibration);
   const complete=el('section','work-section'),tools2=row();complete.append(el('h3','','Complete web presets'),note('Save or load the full audio-node state, including recording FX, in either web interface.'));tools2.append(button('Save web preset',()=>document.getElementById('save').click()),button('Load web preset',()=>document.getElementById('load').click()));complete.append(tools2);content.append(complete);
   const factory=row();factory.append(button('Factory salsa kit',()=>confirm('Replace the current kit with the factory salsa kit?',()=>action(61,5))),button('Reset all bells',()=>confirm('Reset all bells, profiles and edited steps?',()=>action(61,6))));content.append(factory);
  }else if(section==='Arrange'){
   content.append(note('Preset, edited groove or an eight-section chain. Each section spans two bars.'));
   const grid=row('studio-knob-grid');for(const id of data.arrange)grid.append(arrangeControl(id));content.append(grid,button('Edit steps and chain',()=>choose('Steps')),button('Export groove MIDI',()=>midi()));
  }else if(section==='Steps'){
   const top=row();top.append(button('Previous bells',()=>action(0,Math.max(0,Math.floor(slot/4)*4-4))),button('Next bells',()=>action(0,Math.min(count-1,Math.floor(slot/4)*4+4))),button('Copy preset into Edited',()=>confirm('Replace edited steps with the current groove preset?',()=>action(54))));content.append(top,note('Click an empty step to add a hit. Click the selected step again to clear it. Hit types follow the native groove’s execution mappings.'));
   const scroll=el('div','step-scroll');scroll.tabIndex=0;scroll.setAttribute('aria-label','Sixteen-step grid');const grid=el('div','step-grid');grid.setAttribute('role','group');grid.setAttribute('aria-label','Edited groove');scroll.append(grid);
   grid.append(el('span'));for(let n=0;n<16;n++)grid.append(el('span','step-number',String(n+1)));
   const bank=Math.floor(slot/4)*4;for(let b=bank;b<Math.min(bank+4,count);b++){grid.append(el('span','step-bell',`Bell ${b+1}`));for(let j=0;j<16;j++){const index=b*16+j,key=button('',()=>action(50,index),'step-cell');key.dataset.cell=index;key.title=`Bell ${b+1}, step ${j+1}`;grid.append(key);}}content.append(scroll);
   const controls=row('step-edit');controls.append(select('Hit type',data.strokes.map((s,i)=>[i,s]),()=>data.cells?.[data.cell]?.art||0,n=>action(51,n)),numberKnob('Velocity','velocity',1,127,'',n=>action(52,n)),numberKnob('Timing','ms',-40,40,'ms',n=>action(53,n)));content.append(controls);
   content.append(el('h3','','Chain · two bars per section'));const chain=row('chain-grid');for(let i=0;i<8;i++){const options=data.sections.map((s,n)=>[n,s]).filter(([n])=>n>=4&&n<8||(n<4?n:n-4)<count);const choice=select(`Section ${i+1}`,options,()=>get(data.chainIds[i]),n=>action(55,i,n));choice.dataset.section=i;chain.append(choice);}content.append(chain);
   const config=row('studio-knob-grid');for(const id of [data.mode,data.length])config.append(arrangeControl(id));content.append(config);const tools=row();tools.append(button('Start',()=>set(data.transport,get(data.transport)?0:1),'work-transport'),button('Export groove MIDI',()=>midi()));content.append(tools);
  }else if(section==='System'){
   content.append(el('h3','','Engine performance'));const meters=row('system-meters');for(const [key,label]of [['cpu','DSP'],['modes','Active modes'],['peak','Peak']]){const item=el('div');item.append(el('span','',label));const out=el('output');out.dataset.meter=key;item.append(out);meters.append(item);}content.append(meters);
   const modal=el('figure','studio-graph system-modal');modal.innerHTML='<figcaption><strong>Selected bell · modal levels</strong></figcaption><svg viewBox="0 0 480 100" role="img" aria-label="Live modal levels"></svg>';for(let i=0;i<16;i++){const rect=document.createElementNS('http://www.w3.org/2000/svg','rect');rect.setAttribute('x',i*30+2);rect.setAttribute('width',24);modal.querySelector('svg').append(rect);}content.append(modal);
   const tools=row('system-actions');tools.append(button('MIDI learn',()=>action(70,0),'work-learn'),button('Clear controller assignments',()=>confirm('Clear all MIDI controller assignments?',()=>action(70,1))),button('Exploded view',()=>action(70,2),'work-exploded'),button('Key height',()=>action(70,3),'work-height'),button('Record MIDI take',()=>{const stopping=data.recording;action(70,4);if(stopping){midi(true);persist(()=>{});}},'work-record'),button('Export groove MIDI',()=>midi()),button('Performance view',()=>{action(70,6);choose('Performance');}));content.append(tools,note('MIDI learn: start learning, choose a knob, then move a MIDI CC. Direct assignments remain available on each supported knob’s CC badge.'));
   const take=el('output','take-count');content.append(take);
  }else if(section==='Performance'){
   content.append(button('Restore controls',()=>{action(72);choose('All');}));const list=el('div','performance-bells');for(let b=0;b<count;b++){const entry=el('div','performance-bell');entry.append(button(`Bell ${b+1}`,()=>action(0,b)));for(let n=0;n<4;n++){const meter=el('meter');meter.min=0;meter.max=63;meter.dataset.bell=b;meter.dataset.band=n;meter.setAttribute('aria-label',`Bell ${b+1}, band ${n+1}`);entry.append(meter);}list.append(entry);}content.append(list,button('Start',()=>set(data.transport,get(data.transport)?0:1),'work-transport'));
  }
  const message=el('p','work-status');message.setAttribute('role','status');content.append(message);update();
 }
 function update(){
  if(!active||!data)return;ui.update();
  const transport=$('.work-transport');if(transport){transport.textContent=get(data.transport)?'Stop':'Start';transport.setAttribute('aria-pressed',String(!!get(data.transport)));}
  if(section==='Steps'){
   const play=Number(get(data.stepMeter)||0),phase=play?(Math.floor(play)-1+(Number(get(data.clave))===2?8:0))%16:-1;
   for(const key of host.querySelectorAll('[data-cell]')){const index=Number(key.dataset.cell),s=data.cells?.[index];if(!s)continue;key.textContent=s.velocity?'OTBMC'[s.art]:'';key.setAttribute('aria-label',`${key.title}: ${s.velocity?data.strokes[s.art]+', velocity '+s.velocity:'empty'}`);key.setAttribute('aria-pressed',String(index===data.cell));key.classList.toggle('step-on',!!s.velocity);key.classList.toggle('step-playing',index%16===phase);}
   for(const [key,w]of stepWidgets)w.update(data.cells?.[data.cell]?.[key]||0);
   for(const section of host.querySelectorAll('[data-section]'))section.classList.toggle('chain-unused',Number(section.dataset.section)>=get(data.length));
  }
  if(section==='System'){
   for(const out of host.querySelectorAll('[data-meter]')){const key=out.dataset.meter,x=Number(get(data.meters[key])||0);out.textContent=key==='cpu'?`${x.toFixed(1)}%`:key==='modes'?`${x.toFixed(0)} / ${count*16}`:`${(x*100).toFixed(1)}%`;}
   for(const [i,bar]of [...host.querySelectorAll('.system-modal rect')].entries()){const packed=Number(get(data.meters.bands[Math.floor(i/4)])||0),height=((packed>>((i%4)*6))&63)*90/63;bar.setAttribute('y',95-height);bar.setAttribute('height',height);}
   $('.work-learn').textContent=data.learn===-1?'MIDI learn':'Cancel MIDI learn';$('.work-learn').setAttribute('aria-pressed',String(data.learn!==-1));$('.work-exploded').setAttribute('aria-pressed',String(data.exploded));$('.work-height').textContent=`Key height · ${data.keyHeight} px`;$('.work-record').textContent=data.recording?'Stop and save take':'Record MIDI take';$('.work-record').setAttribute('aria-pressed',String(data.recording));$('.take-count').textContent=`${data.takeCount} recorded hits`;
  }
  for(const meter of host.querySelectorAll('meter[data-bell]'))meter.value=(Number(get(data.meters.bells[meter.dataset.bell])||0)>>(6*Number(meter.dataset.band)))&63;
  status(fileMessage||data.message);
 }
 return {show(name){section=name;fileMessage='';stamp='';render();},setActive(value){if(active===value)return;active=value;host.hidden=!value;render();},update(next,currentSlot,currentCount){if(next)data=next;if(currentSlot!==undefined)slot=currentSlot;if(currentCount!==undefined)count=currentCount;if(!active)return;if(stamp!==`${section}:${slot}:${count}:${Math.floor(slot/4)}`)render();else update();},dispose(){for(const [,w]of stepWidgets)w.cancel();ui.dispose();}};
}
