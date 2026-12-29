// SPDX-License-Identifier: MIT
// Native execution data owns persistence. The HTML frame edits an isolated draft.
export function mountKeyConfig(root,view,action,on,releasePiano){
 const piano=root.querySelector('.piano'),dialog=document.createElement('dialog'),frame=document.createElement('iframe');
 dialog.className='execution-profile-dialog';dialog.setAttribute('aria-label','Execution profile editor');
 frame.title='Execution profile editor';frame.src=new URL('./product-profile.html',import.meta.url);dialog.append(frame);root.append(dialog);
 let state,slots=[],opened=-1,ready=false,origin,touch,swallow=new Set(),saving=false,sceneRevision=-1;
 const raw=(id,value=0,other=0)=>view.editor._pulso_ui_action(id,value,other);
 const send=message=>frame.contentWindow?.postMessage(message,location.origin);
 const initialize=()=>{sceneRevision=-1;if(ready&&state)send({type:'foundry-profile-init',key:state,slots});};
 const open=button=>{origin=button;releasePiano();view.releaseKeyboard();action(20,Number(button.dataset.index));};
 // Capture before piano note handlers. A configuration gesture never sounds a note.
 on(piano,'pointerdown',e=>{const b=e.target.closest('button[data-index]');if(!b)return;
  if(e.ctrlKey&&e.button===0){e.preventDefault();e.stopImmediatePropagation();swallow.add(e.pointerId);open(b);return;}
  if(e.pointerType==='touch'){clearTimeout(touch?.timer);touch={id:e.pointerId,x:e.clientX,y:e.clientY};touch.timer=setTimeout(()=>{swallow.add(e.pointerId);open(b);touch=null;},550);}
 },{capture:true});
 on(piano,'pointermove',e=>{if(touch?.id===e.pointerId&&(Math.abs(e.clientX-touch.x)>7||Math.abs(e.clientY-touch.y)>7)){clearTimeout(touch.timer);touch=null;}},{capture:true});
 for(const event of ['pointerup','pointercancel','lostpointercapture'])on(piano,event,e=>{if(touch?.id===e.pointerId){clearTimeout(touch.timer);touch=null;}if(swallow.delete(e.pointerId)){e.preventDefault();e.stopImmediatePropagation();}},{capture:true});
 on(piano,'keydown',e=>{const b=e.target.closest('button[data-index]');if(b&&e.ctrlKey&&e.key==='Enter'){e.preventDefault();e.stopImmediatePropagation();open(b);}},{capture:true});
 on(piano,'contextmenu',e=>{if(e.target.closest('button[data-index]'))e.preventDefault();});
 const close=()=>{action(20,-1);dialog.close();opened=-1;origin?.focus({preventScroll:true});};
 on(dialog,'cancel',e=>{e.preventDefault();send({type:'foundry-profile-request-close'});});
 on(dialog,'click',e=>{const r=dialog.getBoundingClientRect();if(e.target===dialog&&(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom))send({type:'foundry-profile-request-close'});});
 const encoded=q=>({...q,action:q.action==='choke'?1:0,face:['front','bend','side'].indexOf(q.face),shape:q.shape==='rectangle'?1:0,velocitySource:q.velocitySource==='fixed'?1:0,technique:['direct','glance','double'].indexOf(q.gesture),contactPoint:['tip','shoulder','shaft'].indexOf(q.contactPoint),releaseOn:q.gripMode==='release'?1:0,releaseCurve:['linear','exponential','smooth'].indexOf(q.releaseCurve),closeCurve:['linear','exponential','smooth'].indexOf(q.closeCurve)});
 function setDraft(message){
  if(!state||!message.draft)return false;
  const p=Number(message.draft.id?.slice(1)),l=state.layouts.find(l=>l.name===message.layout),part=Number(message.bell)-1;
  if(!Number.isInteger(p)||p<0||p>15||!l||!Number.isInteger(part)||part<0||part>=slots.length)return false;
  raw(21,part,p);raw(22,l.id);const q=encoded(message.draft);
  state.specs.forEach((s,f)=>{const value=Number(q[s.key]);if(Number.isFinite(value))raw(24,f,Math.max(s.min,Math.min(s.max,value)));});return true;
 }
 function name(id,value){value=String(value||'').slice(0,24);for(let i=0;i<8;i++){let word=0;for(let j=0;j<3;j++)word|=(value.charCodeAt(i*3+j)||0)<<(8*j);raw(id,i,word);}}
 on(window,'message',e=>{
  if(e.source!==frame.contentWindow||e.origin!==location.origin)return;const m=e.data;
  if(m?.type==='foundry-profile-ready'){ready=true;initialize();}
  // Show the editor once the iframe has replaced its previous draft.
  else if(m?.type==='foundry-profile-initialized'&&state&&m.note===opened&&!dialog.open)dialog.showModal();
  else if(m?.type==='foundry-profile-close')close();
  else if(m?.type==='foundry-profile-scene-request'&&setDraft(m)){if(m.resetCamera)raw(34);action(35);}
  else if(m?.type==='foundry-profile-pick'&&Number.isFinite(m.x)&&Number.isFinite(m.y)&&setDraft(m)){action(37,m.x,m.y);}
  else if(m?.type==='foundry-profile-camera'&&state){const c=m.camera;if(m.reset)action(34);else if(c&&['yaw','pitch','zoom','x','y'].every(k=>Number.isFinite(c[k]))){raw(31,c.yaw,c.pitch);raw(32,c.zoom,c.x);action(33,c.y);}}
  else if(m?.type==='foundry-profile-save'&&setDraft(m)){
   raw(26,!!m.options?.createProfile,!!m.options?.createLayout);name(27,m.options?.profileName);name(28,m.options?.layoutName);saving=true;action(29);
  }else if(m?.type==='foundry-profile-audition'&&setDraft(m))action(30);
 });
 return {update(layout){slots=layout.slots;state=layout.key;
  if(!state){if(dialog.open)dialog.close();opened=-1;saving=false;return;}
  if(saving){saving=false;if(state.error)send({type:'foundry-profile-error',message:state.error});}
  if(opened!==state.note){opened=state.note;initialize();}
  if(ready&&state.scene&&sceneRevision!==state.scene.revision){sceneRevision=state.scene.revision;send({type:'foundry-profile-scene',scene:state.scene});}
 },dispose(){clearTimeout(touch?.timer);dialog.close();dialog.remove();}};
}
