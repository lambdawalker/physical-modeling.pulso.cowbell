// SPDX-License-Identifier: MIT
// Reproduce an audio snapshot between a media-query change and its event.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
module.exports=async()=>{
 const oldWindow=global.window,oldStorage=global.localStorage,handlers=new Map(),storage=new Map();
 global.window={};global.localStorage={getItem:k=>storage.get(k)||null,setItem:(k,v)=>storage.set(k,v)};
 let memory;
 try{
  const {cameraMemory}=await import('data:text/javascript,'+encodeURIComponent(fs.readFileSync(path.join(__dirname,'product-camera.js'),'utf8')));
  const original={yaw:1.2,pitch:.3,zoom:1.1,x:80,y:-35,rack:true};let camera={...original};const portrait={matches:false};
  const refresh=()=>memory.observe({camera:{...camera}});
  const view={editor:{_pulso_ui_action(id,a,b){if(id===12){camera.yaw=a;camera.pitch=b;}if(id===13){camera.zoom=a;camera.rack=!!b;}if(id===14){camera.x=a;camera.y=b;}}}};
  memory=cameraMemory(()=>view,refresh,portrait,(target,event,callback)=>handlers.set(event,callback));refresh();memory.start();
  portrait.matches=true;refresh();handlers.get('change')();assert.equal(camera.rack,false);
  // Duplicate/coalesced events must not replace the saved landscape pose.
  handlers.get('change')();
  portrait.matches=false;refresh();handlers.get('change')();assert.deepEqual(camera,original,'Queued portrait snapshot cannot overwrite the landscape pose');
  portrait.matches=true;handlers.get('change')();camera.yaw=2;refresh();handlers.get('pagehide')();memory.dispose();
  camera={...original};handlers.clear();memory=cameraMemory(()=>view,refresh,portrait,(target,event,callback)=>handlers.set(event,callback));refresh();memory.start();assert.equal(camera.yaw,2);assert.equal(camera.rack,false);
  portrait.matches=false;refresh();handlers.get('change')();assert.deepEqual(camera,original,'Portrait reload and queued snapshot preserve the original landscape camera');
 }finally{memory?.dispose();if(oldWindow===undefined)delete global.window;else global.window=oldWindow;if(oldStorage===undefined)delete global.localStorage;else global.localStorage=oldStorage;}
};
