// SPDX-License-Identifier: MIT
// Run against the built WAM, native browser adapter and WebGL scene.
const {chromium}=require('playwright');
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{
 const file=path.resolve(root,'.'+req.url.split('?')[0]);
 if(!file.startsWith(root+path.sep))return res.writeHead(403).end();
 fs.readFile(file,(error,data)=>{if(error)return res.writeHead(404).end();res.setHeader('Content-Type',file.endsWith('.js')?'text/javascript':file.endsWith('.css')?'text/css':file.endsWith('.wasm')?'application/wasm':'text/html');res.end(data);});
});
(async()=>{
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
 try{
  const page=await browser.newPage({viewport:{width:1280,height:1000},hasTouch:true}),errors=[];
  page.on('pageerror',error=>errors.push(error.message));
  await page.addInitScript(()=>{
   if(!localStorage.getItem('foundry-instrument-layout-v1'))localStorage.setItem('foundry-html-layout-v1',JSON.stringify({width:46,height:410,collapsed:false,searchAll:true}));
   window.worklets=0;window.draws=0;window.peak=0;
   addEventListener("message",e=>{if(e.data?.type==="foundry-profile-scene")window.testProfileScene=e.data.scene;});
   for(const type of [WebGLRenderingContext,WebGL2RenderingContext]){const original=type.prototype.drawArrays;type.prototype.drawArrays=function(...args){window.draws++;return original.apply(this,args);};}
   const Node=AudioWorkletNode;window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;window.worklets++;const meter=args[0].createAnalyser();this.connect(meter);const samples=new Float32Array(meter.fftSize);setInterval(()=>{meter.getFloatTimeDomainData(samples);for(const value of samples)window.peak=Math.max(window.peak,Math.abs(value));},10);}};
  });
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html?view=html`);
  await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
  await page.waitForFunction(()=>document.querySelector('canvas').clientWidth>100&&window.draws>0);
  const read=id=>page.evaluate(async id=>(await testNode.getParameterValues(false,id))[id].value,id);
  const count=()=>page.locator('.bell-count output').textContent();
  assert.equal(await page.locator('.pulso-layout .instrument-workspace').count(),1,'Foundry mounts the shared workspace');
  assert.equal(await page.locator('.slot-strip .slot-card[aria-pressed="true"]').count(),1);
  assert((await page.locator('.slot-card').first().locator('strong').textContent()).trim(),'Slot cards show the native preset code');
  const initialSlots=Number(await count());await page.getByRole('button',{name:`Add bell ${initialSlots+1}`,exact:true}).click();assert.equal(Number(await count()),initialSlots+1,'Empty shared slot cards add an instrument');await page.getByRole('button',{name:'Remove last bell'}).click();
  await page.evaluate(()=>Promise.all(['16px Alata','600 13px "Instrument Sans"','500 11px "Spline Sans Mono"','16px "Material Symbols Outlined"'].map(font=>document.fonts.load(font))));
  assert(await page.evaluate(()=>[...document.fonts].every(font=>font.status!=='error')),'Bundled reference fonts load');
  const resonance=page.getByRole('button',{name:'Resonance preview',exact:true});
  await resonance.click();assert.equal(await resonance.getAttribute('aria-pressed'),'true');await resonance.click();assert.equal(await resonance.getAttribute('aria-pressed'),'false');
  const before=await read('0');
  await page.getByRole('button',{name:/Select bell 2:/}).click();await page.getByRole('button',{name:'Play',exact:true}).click();
  await page.locator('.controls-panel .knob[data-base="40"]').waitFor();
  const profile=page.locator('.bell-profile'),next=await profile.locator('option').first().getAttribute('value');await profile.selectOption(next);
  await page.waitForFunction(async value=>(await testNode.getParameterValues(false,'46'))['46'].value===Number(value),next);
  assert.equal(await read('0'),before,'Editing bell 2 leaves bell 1 untouched');
  const initial=Number(await count());await page.getByRole('button',{name:'Add bell',exact:true}).click();assert.equal(Number(await count()),initial+1);assert.equal(await page.locator('.selected-bell').textContent(),`BELL ${initial+1}`);
  await page.getByRole('button',{name:'Remove last bell'}).click();assert.equal(Number(await count()),initial);
  await page.getByRole('button',{name:/Select bell 1:/}).click();
  const auditionSaved=await page.evaluate(()=>testNode.getParameterValues(false));
  const padRoot=page.locator('.gesture-dock .surface-pad'),xInput=padRoot.locator('.surface-x'),yInput=padRoot.locator('.surface-y');
  await xInput.fill('80');await xInput.press('Enter');await yInput.fill('42');await yInput.press('Enter');
  await padRoot.locator('.surface-map').focus();await page.keyboard.press('ArrowRight');assert.equal(await xInput.inputValue(),'81');
  const settings=padRoot.getByRole('button',{name:'Position variation',exact:true}),closeSettings=padRoot.getByRole('button',{name:'Close position variation'});
  const setDepths=async(x,y)=>{await settings.click();for(const [id,value]of [['x',x],['y',y]]){const input=padRoot.locator(`.surface-popover input[data-parameter="${id}"]`);await input.fill(String(value));await input.press('Tab');}await closeSettings.click();};
  const depths=()=>padRoot.locator('.surface-popover input[data-parameter]').evaluateAll(inputs=>['x','y'].map(id=>Number(inputs.find(e=>e.dataset.parameter===id).value)));
  const dragDepths=async(dx,dy)=>{const box=await padRoot.locator('.surface-map').boundingBox(),x=box.x+box.width/2,y=box.y+box.height/2;await page.mouse.move(x,y);await page.keyboard.down('Shift');await page.mouse.down();await page.keyboard.up('Shift');await page.mouse.move(x+box.width*dx,y+box.height*dy,{steps:4});await page.mouse.up();};
  const expectDepths=(x,y)=>page.waitForFunction(({x,y})=>['x','y'].every((id,i)=>Math.abs(Number(document.querySelector(`.gesture-dock .surface-popover input[data-parameter="${id}"]`).value)-(i?y:x))<.6),{x,y});
  await setDepths(20,25);await dragDepths(.15,-.1);await expectDepths(35,35);
  assert.equal(await xInput.inputValue(),'81');assert.equal(await yInput.inputValue(),'42');
  await dragDepths(-2,2);await expectDepths(0,0);await dragDepths(2,-2);await expectDepths(100,100);
  await setDepths(20,25);const physical=padRoot.locator('.surface-physical');if(await physical.getAttribute('aria-pressed')==='true')await physical.click();
  const map=await padRoot.locator('.surface-map').boundingBox();await page.mouse.click(map.x+map.width*(3+300*.25)/306,map.y+map.height*(3+300*.3)/306);
  assert.equal(await xInput.inputValue(),'32');assert.equal(await yInput.inputValue(),'89');assert.deepEqual(await depths(),[20,25]);
  await padRoot.getByRole('button',{name:'Surface 2: Bend',exact:true}).click();assert.equal(await padRoot.locator('[data-surface="3"]').getAttribute('aria-pressed'),'true');assert.equal(await page.locator('.focus-bell').getAttribute('aria-label'),'Show rack','Choosing a surface uses the native focused camera');
  await padRoot.getByRole('button',{name:'Rectangle variation',exact:true}).click();assert.equal(await padRoot.locator('[data-variation="1"]').getAttribute('aria-pressed'),'true');
  await settings.click();const angle=padRoot.getByRole('spinbutton',{name:'Area angle value',exact:true});await angle.fill('47');await angle.press('Tab');await closeSettings.click();
  assert.deepEqual(await page.evaluate(()=>testNode.getParameterValues(false)),auditionSaved,'Local position, shape, spread and angle leave saved host parameters untouched');
  await page.evaluate(()=>window.peak=0);await padRoot.getByRole('button',{name:'Audition',exact:true}).click();await page.waitForFunction(()=>window.peak>1e-6);
  await page.getByRole('button',{name:'All',exact:true}).click();
  for(const group of ['Mount','Condition','Microphones','Room','FX','Model / I/O']){await page.getByRole('combobox',{name:'More control groups'}).selectOption(group);assert(await page.locator('.controls-panel .knob').count()>0,`${group} has real controls`);}
  await page.getByRole('button',{name:'Library',exact:true}).click();assert(await page.locator('.library-panel').isVisible());
  await page.getByRole('button',{name:'All',exact:true}).click();assert((await page.locator('.controls-panel .knob').count())>24,'All controls mounted without pagination');assert.equal(await page.locator('.paging').count(),0);
  // Every control is reachable inside the panel, without growing the page.
  const last=page.locator('.controls-panel .knob').last();await last.scrollIntoViewIfNeeded();
  assert(await last.isVisible());const lastBox=await last.boundingBox(),panelBox=await page.locator('.controls-scroll').boundingBox();assert(lastBox.y+lastBox.height<=panelBox.y+panelBox.height+1);
  await page.locator('.controls-scroll').evaluate(el=>el.scrollTop=0);
  const ringCard=page.locator('.controls-panel .pulso-knob:has(.concentric)').first(),ring=await ringCard.locator('.concentric').boundingBox();assert(Math.abs(ring.width-ring.height)<1);for(const dial of await ringCard.locator('.dial').all()){const hit=await dial.boundingBox();assert(hit.width>=44&&hit.height>=44,'Both independent controls have usable pointer targets');}
  const aligned=async()=>{const stage=await page.locator('.stage-card').boundingBox(),controls=await page.locator('.controls-scroll').boundingBox();assert(Math.abs(stage.y-controls.y)<1&&Math.abs(stage.height-controls.height)<1,'Shared stage and controls have identical top and height');return {stage,controls};};
  await aligned();
  const width=page.getByRole('separator',{name:'Stage width'});assert.equal(await width.getAttribute('aria-valuenow'),'46','Legacy stage width migrates');await width.focus();await page.keyboard.press('ArrowRight');assert.equal(await width.getAttribute('aria-valuenow'),'48');
  const height=page.getByRole('separator',{name:'Workspace height'});assert.equal(await height.getAttribute('aria-valuenow'),'410','Legacy workspace height migrates');await height.focus();await page.keyboard.press('ArrowDown');assert.equal(await height.getAttribute('aria-valuenow'),'430');
  const originalSize=await aligned(),wb=await width.boundingBox();await page.mouse.move(wb.x+wb.width/2,wb.y+wb.height/2);await page.mouse.down();await page.mouse.move(wb.x+wb.width/2+30,wb.y+wb.height/2);await page.mouse.up();assert((await aligned()).stage.width>originalSize.stage.width,'Pointer width resize changes the shared columns');
  const hb=await height.boundingBox();await page.mouse.move(hb.x+hb.width/2,hb.y+hb.height/2);await page.mouse.down();await page.mouse.move(hb.x+hb.width/2,hb.y+hb.height/2+24);await page.mouse.up();assert((await aligned()).stage.height>originalSize.stage.height,'Pointer height resize changes both panels');
  const resized=await page.evaluate(()=>JSON.parse(localStorage.getItem('foundry-instrument-layout-v1')));
  const saved=await page.evaluate(async()=>{window.originalNode=testNode;return testNode.getParameterValues(false,'0','10','6');});
  for(const [width,height]of [[1280,1000],[390,844],[320,844],[752,1100],[844,390]]){
   await page.setViewportSize({width,height});await page.waitForTimeout(180);
   assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1),`No horizontal page overflow at ${width}×${height}`);
   assert(await page.evaluate(()=>document.documentElement.scrollHeight<=Math.max(innerHeight,document.querySelector('main').getBoundingClientRect().height)+1),'Hidden knob labels do not enlarge the page');
   const portrait=width<=900&&height>width;
   if(!portrait)await aligned();
   const adjacent=portrait&&width>=560;
   await page.waitForFunction(adjacent=>!!document.querySelector('.portrait-dock-host .gesture-dock')===adjacent,adjacent);
   const pad=await page.locator('.gesture-dock .surface-map').boundingBox(),shapes=await page.locator('.gesture-dock .surface-tools').boundingBox();
   assert(Math.abs((pad.y+pad.height/2)-(shapes.y+shapes.height/2))<2,`Shape buttons align with the map top and bottom at ${width}x${height}: ${JSON.stringify({pad,shapes})}`);
   assert.equal(await page.locator('.gesture-knobs .knob').count(),0,'Audition map has no retired gesture or grip knobs');
   assert(Math.abs(pad.width-pad.height)<1,'Audition map remains square');
   const dock=await page.locator('.gesture-dock').boundingBox();assert(pad.x>=dock.x&&shapes.x+shapes.width<=dock.x+dock.width+1,'Map and shape buttons fit inside the dock');
   const canvas=await page.locator('canvas').boundingBox();assert(canvas.width>60&&canvas.height>30,'Visible stage has a drawable size');assert(Math.abs(canvas.width/canvas.height-604/376)<.02,'Scene projection is not stretched');const stage=await page.locator('.stage-canvas').boundingBox();assert(canvas.width>=stage.width-1&&canvas.height>=stage.height-1,'3D covers the whole container');
   await page.locator('.stage-panel>summary').click();await page.waitForFunction(()=>document.querySelector('.foundry-instrument').classList.contains('stage-collapsed'));
   assert(await page.locator('.landscape-dock-host .gesture-dock').isVisible(),'Collapse keeps the same audition dock available outside the stage');
   await page.waitForTimeout(100);const draws=await page.evaluate(()=>window.draws);await page.waitForTimeout(180);assert.equal(await page.evaluate(()=>window.draws),draws,'Collapsed scene stops WebGL drawing');
   await page.evaluate(()=>window.peak=0);await page.locator('.piano button[data-midi="60"]').click();await page.waitForFunction(()=>window.peak>1e-6);
   assert(await page.evaluate(()=>testNode===originalNode&&worklets===1),'Layout changes keep the existing audio worklet');
   assert.deepEqual(await page.evaluate(()=>testNode.getParameterValues(false,'0','10','6')),saved,'Layout changes preserve sound settings');
   if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.evaluate(()=>scrollTo(0,0));await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,`foundry-${width}x${height}-collapsed.png`),fullPage:true});}
   await page.getByRole('button',{name:'Expand 3D view'}).click();await page.waitForFunction(()=>!document.querySelector('.foundry-instrument').classList.contains('stage-collapsed'));await page.locator('canvas').scrollIntoViewIfNeeded();await page.waitForFunction(old=>window.draws>old,draws);
   if(process.env.SCREENSHOT_DIR){await page.evaluate(()=>scrollTo(0,0));await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,`foundry-${width}x${height}-expanded.png`),fullPage:true});}
  }
  // Preferences survive a UI swap; the audio node and sound state stay live.
  await page.locator('.stage-panel>summary').click();await page.waitForFunction(()=>document.querySelector('.stage-collapsed'));
  await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');
  await page.selectOption('#view','html');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');
  assert(await page.locator('.stage-collapsed').count());assert(await page.evaluate(()=>testNode===originalNode&&worklets===1));
  const recalled=await page.evaluate(()=>JSON.parse(localStorage.getItem('foundry-instrument-layout-v1')));assert.equal(recalled.width,resized.width);assert.equal(recalled.height,resized.height,'Shared resize preferences survive UI replacement');
  await require('./test-ergonomics.cjs')(page);
  await require('./test-studio.cjs')(page);
  try{await require('./test-native-panels.cjs')(page);}catch(error){
   console.error('Panel failure',JSON.stringify({errors,state:await page.evaluate(()=>({polar:document.querySelector('.recording-polar')?.dataset,fields:[...document.querySelectorAll('.recording-panel select')].map(e=>({label:e.getAttribute('aria-label'),id:e.dataset.parameter,value:e.value})),status:document.querySelector('.work-status')?.textContent}))}));
   if(process.env.SCREENSHOT_DIR)await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,'panels-failure.png'),fullPage:true});throw error;
  }
  assert.deepEqual(errors,[]);console.log(JSON.stringify({product:'Foundry',layouts:10,selection:true,profiles:true,xyAudition:true,shiftMapVariation:true,alignedMapButtons:true,splitters:true,collapsedRenderingPaused:true,sameAudioWorklet:true}));
 }finally{await browser.close();server.close();}
})().catch(error=>{console.error(error);process.exitCode=1;server.close();});
