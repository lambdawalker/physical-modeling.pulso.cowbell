// SPDX-License-Identifier: MIT
// Portrait focus is temporary. Keep the landscape pose separately so a reload
// on a phone cannot overwrite the view the user expects when rotating back.
const key='foundry-html-camera-v1';
const valid=c=>c&&typeof c.rack==='boolean'&&['yaw','pitch','zoom','x','y'].every(k=>Number.isFinite(c[k]));
export function cameraMemory(getView,refresh,portrait,on){
 let ready=false,changing=false,landscape=null,current=null,last='',timer;
 function flush(){clearTimeout(timer);if(!ready)return;try{localStorage.setItem(key,JSON.stringify({landscape,portrait:portrait.matches?current:null}));}catch{}}
 function observe(layout){
  if(!valid(layout.camera))return;current={...layout.camera};
  if(!ready||changing)return;
  if(!portrait.matches)landscape=current;
  const signature=JSON.stringify([landscape,portrait.matches?current:null]);
  if(signature!==last){last=signature;clearTimeout(timer);timer=setTimeout(flush,200);}
 }
 function restore(c){if(!valid(c))return;const e=getView().editor;e._pulso_ui_action(12,c.yaw,c.pitch);e._pulso_ui_action(13,c.zoom,Number(c.rack));e._pulso_ui_action(14,c.x,c.y);refresh();}
 function transition(){
  changing=true;
  if(portrait.matches){landscape={...current};restore({...current,rack:false});}
  else restore(landscape);
  changing=false;flush();
 }
 function start(){
  let saved;try{saved=JSON.parse(localStorage.getItem(key));}catch{}
  landscape=valid(saved?.landscape)?saved.landscape:current;
  restore(portrait.matches?valid(saved?.portrait)?saved.portrait:{...landscape,rack:false}:landscape);
  ready=true;flush();on(portrait,'change',transition);on(window,'pagehide',()=>{refresh();flush();});
 }
 return {observe,start,dispose(){refresh();flush();ready=false;clearTimeout(timer);}};
}
