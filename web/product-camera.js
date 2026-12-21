// SPDX-License-Identifier: MIT
// Portrait focus is temporary. Keep the landscape pose separately so a reload
// on a phone cannot overwrite the view the user expects when rotating back.
const key='foundry-html-camera-v1';
const valid=c=>c&&typeof c.rack==='boolean'&&['yaw','pitch','zoom','x','y'].every(k=>Number.isFinite(c[k]));
export function cameraMemory(getView,refresh,portrait,on){
 let ready=false,changing=false,inPortrait=portrait.matches,landscape=null,current=null,last='',timer;
 function flush(){clearTimeout(timer);if(!ready)return;try{localStorage.setItem(key,JSON.stringify({landscape,portrait:inPortrait?current:null}));}catch{}}
 // Use the applied mode: matchMedia.matches can change before its event,
 // while an audio snapshot is already queued. It must not overwrite the
 // landscape pose with the still-focused portrait camera in that interval.
 function observe(layout){
  if(!valid(layout.camera))return;current={...layout.camera};
  if(!ready||changing)return;
  if(!inPortrait)landscape=current;
  const signature=JSON.stringify([landscape,inPortrait?current:null]);
  if(signature!==last){last=signature;clearTimeout(timer);timer=setTimeout(flush,200);}
 }
 function restore(c){if(!valid(c))return;const e=getView().editor;e._pulso_ui_action(12,c.yaw,c.pitch);e._pulso_ui_action(13,c.zoom,Number(c.rack));e._pulso_ui_action(14,c.x,c.y);refresh();}
 function transition(){
  const next=portrait.matches;if(next===inPortrait)return;
  changing=true;
  if(next){landscape={...current};restore({...current,rack:false});}
  else restore(landscape);
  inPortrait=next;changing=false;flush();
 }
 function start(){
  inPortrait=portrait.matches;
  let saved;try{saved=JSON.parse(localStorage.getItem(key));}catch{}
  landscape=valid(saved?.landscape)?saved.landscape:current;
  restore(inPortrait?valid(saved?.portrait)?saved.portrait:{...landscape,rack:false}:landscape);
  ready=true;flush();on(portrait,'change',transition);on(window,'pagehide',()=>{refresh();flush();});
 }
 return {observe,start,dispose(){refresh();flush();ready=false;clearTimeout(timer);}};
}
