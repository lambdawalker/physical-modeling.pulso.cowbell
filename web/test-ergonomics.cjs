// SPDX-License-Identifier: MIT
// Called by the real-engine layout test, including its CI browser run.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
module.exports=async function ergonomics(page){
 await require('./test-camera.cjs')();
 const waitReady=()=>page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
 await page.setViewportSize({width:1280,height:1000});
 if(await page.locator('.stage-collapsed').count())await page.getByRole('button',{name:'Expand 3D view'}).click();
 const scopeButton=page.locator('.search-scope');assert((await scopeButton.innerText()).trim().length>0,'Search scope has a visible text label');assert(await scopeButton.evaluate(el=>{const s=getComputedStyle(el);return s.color!==s.backgroundColor&&el.clientWidth>0;}),'Search scope label contrasts with its background');
 const search=page.getByRole('searchbox',{name:'Find a parameter'}),cards=page.locator('.controls-panel .knob');
 await page.getByRole('combobox',{name:'More control groups'}).selectOption('FX');const fx=new Set((await cards.evaluateAll(nodes=>nodes.map(n=>n.dataset.base))).slice(2));const recording=page.getByRole('region',{name:'Mic and FX',exact:true});for(const tab of ['Shape','Space']){await recording.getByRole('tab',{name:tab,exact:true}).click();for(const id of await cards.evaluateAll(nodes=>nodes.map(n=>n.dataset.base)))fx.add(id);}assert(fx.size>10);
 await page.getByRole('button',{name:'All',exact:true}).click();await cards.first().hover();await page.keyboard.type('FX');assert.equal(await search.inputValue(),'FX');const found=new Set(await cards.evaluateAll(nodes=>nodes.map(n=>n.dataset.base)));assert([...fx].every(id=>found.has(id)),'Typing over knobs searches controls across all FX panels');assert(!found.has('32')&&!found.has('33'),'FX search does not include microphone placement');
 await page.evaluate(()=>{
  window.routingMidi=[];
  const schedule=testNode.scheduleEvents;
  testNode.scheduleEvents=function(...events){
   for(const event of events)if(event.type==='wam-midi')routingMidi.push([...event.data.bytes]);
   return schedule.apply(this,events);
  };
 });
 try{
  await page.locator('canvas').hover();
  await page.keyboard.press('q');
  await page.waitForFunction(()=>routingMidi.some(([status,,velocity])=>(status&240)===144&&velocity>0));
  assert.equal(await search.inputValue(),'FX','Leaving hover-search keeps the query and restores performance');
  await page.locator('.piano').hover();
  await page.evaluate(()=>{routingMidi.length=0;});
  await page.keyboard.press('q');
  await page.waitForFunction(()=>routingMidi.some(([status,,velocity])=>(status&240)===144&&velocity>0));
  await search.click();
  await page.locator('canvas').hover();
  await page.evaluate(()=>{routingMidi.length=0;});
  await page.keyboard.press('q');
  assert.match(await search.inputValue(),/q/i,'A deliberate click keeps search focused');
  assert.equal(await page.evaluate(()=>routingMidi.length),0,'Typing in an explicitly focused search does not play a note');
 }finally{
  await page.evaluate(()=>{delete testNode.scheduleEvents;delete window.routingMidi;});
 }
 await search.press('Escape');assert.equal(await search.inputValue(),'');
 await search.press('Tab');await page.getByRole('button',{name:'Shell',exact:true}).hover();await page.keyboard.type('shell');assert.equal(await search.inputValue(),'shell');assert(await cards.count()>7,'Category search includes other bells');
 await page.getByRole('button',{name:'Clear knob search'}).click();assert.equal(await search.inputValue(),'');assert(await page.getByRole('button',{name:'Clear knob search'}).isDisabled());
 await search.fill('rebound');const allSlots=await cards.count();assert(await page.locator('.knob-slot').count()>0);await page.getByRole('button',{name:'Search all slots'}).click();assert(await cards.count()<allSlots);assert.equal(await page.locator('.knob-slot').count(),0);await page.getByRole('button',{name:'Search all slots'}).click();await search.press('Escape');
 await search.fill('no-such-control');assert.equal(await cards.count(),0);assert.match(await page.locator('.search-feedback').textContent(),/No matching/);await search.press('Escape');
 const tuning=page.locator('.controls-panel .knob[data-base="0"]');await tuning.locator('input').first().fill('600');await tuning.locator('input').first().press('Enter');await tuning.hover();await page.keyboard.type('decay');assert.equal(await search.inputValue(),'decay','Typing starts search after finishing a numeric edit');await search.press('Escape');
 const card=page.locator('.controls-panel .knob:has(.concentric)').first(),base=await card.getAttribute('data-base'),depth=await card.locator('.dial-outer').getAttribute('data-parameter');
 const values=()=>page.evaluate(async ids=>{const v=await testNode.getParameterValues(false,...ids);return ids.map(id=>v[id].value);},[base,depth]);
 const before=await values();await card.hover();await page.keyboard.down('Control');await page.mouse.wheel(0,-100);await page.keyboard.up('Control');await page.waitForFunction(async({base,v})=>(await testNode.getParameterValues(false,base))[base].value>v,{base,v:before[0]});let after=await values();assert.equal(after[1],before[1]);
 await page.keyboard.down('Control');await page.keyboard.down('Shift');await page.mouse.wheel(0,-100);await page.keyboard.up('Shift');await page.keyboard.up('Control');await page.waitForFunction(async({depth,v})=>(await testNode.getParameterValues(false,depth))[depth].value>v,{depth,v:after[1]});assert.equal((await values())[0],after[0]);
 const variation=page.getByRole('button',{name:'Position variation',exact:true}),close=page.getByRole('button',{name:'Close position variation'});
 await variation.click();assert(await close.isVisible());await close.click();assert(!(await close.isVisible()));
 await variation.click();await page.locator('.foundry-wordmark').click();assert(!(await close.isVisible()));
 await variation.click();await page.keyboard.press('Escape');assert(!(await close.isVisible()));assert(await variation.evaluate(el=>el===document.activeElement));
 // Ctrl-click opens a draft editor; Save commits to the real execution book.
 assert.equal(await page.locator('.key-config-strip').count(),0,'Keys have no separate edit-button strip');
 const key=page.locator('.piano button[data-midi="60"]'),dialog=page.locator('.execution-profile-dialog');
 const editor=page.frameLocator('iframe[title="Execution profile editor"]');
 const profileShot=async(name,target)=>{if(!process.env.SCREENSHOT_DIR)return;fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await editor.locator('#editor').evaluate(el=>{el.scrollTop=0;document.scrollingElement.scrollTop=0;const content=document.querySelector('.editor-body');if(content)content.scrollTop=0;});if(target)await editor.locator(target).scrollIntoViewIfNeeded();await dialog.screenshot({path:path.join(process.env.SCREENSHOT_DIR,'foundry-profile-controls-'+name+'.png')});};
 await key.scrollIntoViewIfNeeded();await key.click({modifiers:['Control']});await dialog.waitFor();
 await editor.locator('#profile').selectOption('p1');await editor.locator('#bell').selectOption('2');
 const keyBefore=await page.evaluate(()=>testNode.getParameterValues(false));
 await editor.locator('#profile-mode').click();await editor.locator('#copy-name').fill('My hit');
 assert.match(await editor.locator('#impact-title').textContent(),/Only this key/);
 await editor.getByLabel('X position value',{exact:true}).fill('88');await editor.getByLabel('X position value',{exact:true}).press('Tab');
 const source=editor.getByRole('combobox',{name:'Velocity source'}),contact=editor.locator('.knob-card[data-id="contactPoint"]');
 assert.equal(await editor.locator('#strike-knobs select').count(),1,'Velocity source stays a dropdown');
 assert(await contact.evaluate(el=>el.classList.contains('pulso-knob')),'Profile fields use the same shared control as the main editor');
 assert((await editor.locator('.knob-assignments').allTextContents()).every(text=>text===''),'Profile knobs do not render controller placeholders');
 const velocity=editor.locator('.knob-card[data-id="velocity"]'),velocityBase=velocity.locator('.dial-inner'),velocityDepth=velocity.locator('.dial-outer');
 await source.selectOption('midi');assert(await velocityBase.isDisabled(),'Incoming MIDI owns the base velocity');assert(!(await velocityDepth.isDisabled()),'MIDI velocity still permits independent variation');
 const velocityVarInput=velocity.locator('.variation-readout input');await velocityVarInput.fill('20');await velocityVarInput.press('Tab');await velocityDepth.press('ArrowRight');assert.equal(await velocityVarInput.inputValue(),'21');

 await source.selectOption('fixed');assert.equal(await source.inputValue(),'fixed');
 await contact.locator('.dial-inner').press('Home');await contact.locator('.dial-inner').press('ArrowRight');
 assert.equal(await contact.locator('.choice-readout').textContent(),'Shoulder');
 await editor.getByLabel('Grip amount value',{exact:true}).fill('80');await editor.getByLabel('Grip amount value',{exact:true}).press('Tab');
 await editor.locator('#grip-release-toggle').check();await editor.locator('#release-curve').selectOption('linear');
 const linear=await editor.locator('#grip-envelope').getAttribute('d');await editor.locator('#release-curve').selectOption('smooth');
 assert.notEqual(await editor.locator('#grip-envelope').getAttribute('d'),linear,'Release curve changes the actual envelope');
 assert.deepEqual(await page.evaluate(()=>testNode.getParameterValues(false)),keyBefore,'Draft edits do not mutate saved parameters');
 await page.evaluate(()=>window.peak=0);await editor.locator('#strike-surface .surface-map').click({button:'right'});
 await page.waitForFunction(()=>window.peak>1e-6);assert.match(await editor.locator('#preview-result').textContent(),/Auditioning draft/);
 assert.deepEqual(await page.evaluate(()=>testNode.getParameterValues(false)),keyBefore,'Audition never saves the draft');
 // Closing and withdrawal are independent, persisted profile quantities.
 await editor.locator('#withdraw-toggle').check();await editor.getByLabel('Withdraw after value',{exact:true}).fill('25');await editor.getByLabel('Withdraw after value',{exact:true}).press('Tab');
 await editor.locator('#close-toggle').check();await editor.getByLabel('Closing time value',{exact:true}).fill('75');await editor.getByLabel('Closing time value',{exact:true}).press('Tab');
 const coordinates=await editor.getByLabel('X position value',{exact:true}).inputValue();await editor.locator('#strike-surface .surface-physical').click();assert.equal(await editor.getByLabel('X position value',{exact:true}).inputValue(),coordinates,'Display shape preserves the strike coordinates');
 const outline=await editor.locator('#strike-surface .surface-outline').getAttribute('d');assert(!outline.startsWith('M0,0'),'Actual surface narrows at the crown');
 await editor.locator('#bell-canvas[data-revision]').waitFor();const revision=await editor.locator('#bell-canvas').getAttribute('data-revision');
 await editor.getByRole('button',{name:'Zoom in profile camera',exact:true}).click();await page.waitForFunction(old=>{const revision=document.querySelector('.execution-profile-dialog iframe')?.contentDocument?.getElementById('bell-canvas')?.dataset.revision;return revision&&revision!==old;},revision);
 assert.deepEqual(await page.evaluate(()=>testNode.getParameterValues(false)),keyBefore,'Camera and shape toggles never change saved sound parameters');
 // A real click in the native mesh must place and audition the isolated draft.
 const serial=await editor.locator('body').evaluate(()=>window.testProfileScene?.pickSerial||0);let picked=false;
 const viewport=await editor.locator('#bell-canvas').boundingBox();
 for(const [x,y]of [[.5,.6],[.5,.5],[.4,.6],[.6,.6],[.5,.7]]){
  await page.evaluate(()=>window.peak=0);await page.mouse.click(viewport.x+viewport.width*x,viewport.y+viewport.height*y);
  try{await page.waitForFunction(previous=>(document.querySelector('.execution-profile-dialog iframe')?.contentWindow?.testProfileScene?.pickSerial||0)>previous,serial,{timeout:1200});picked=true;break;}catch{}
 }
 assert(picked,'Clicking a visible bell surface uses the native depth-tested picker');await page.waitForFunction(()=>window.peak>1e-6);
 const pickedPoint=await editor.locator('body').evaluate(()=>window.testProfileScene.point);
 assert.equal(Number(await editor.getByLabel('X position value',{exact:true}).inputValue()),pickedPoint.x);assert.equal(Number(await editor.getByLabel('Y position value',{exact:true}).inputValue()),pickedPoint.y);
 assert.deepEqual(await page.evaluate(()=>testNode.getParameterValues(false)),keyBefore,'3D draft placement and audition never save parameters');
 await editor.getByLabel('X position value',{exact:true}).fill('88');await editor.getByLabel('X position value',{exact:true}).press('Tab');

 await editor.locator('#save').click();await dialog.waitFor({state:'hidden'});
 await key.click({modifiers:['Control']});await dialog.waitFor();
 assert.equal(await editor.locator('#profile option:checked').textContent(),'My hit');assert.equal(await editor.locator('#bell').inputValue(),'2');
 assert.equal(await editor.getByLabel('X position value',{exact:true}).inputValue(),'88');assert.equal(await editor.locator('#release-curve').inputValue(),'smooth');
 assert.equal(await source.inputValue(),'fixed');assert.equal(await contact.locator('.choice-readout').textContent(),'Shoulder','Stepped Strike choices survive save/reopen');
 assert(await editor.locator('#close-toggle').isChecked());assert(await editor.locator('#withdraw-toggle').isChecked());assert.equal(await editor.getByLabel('Closing time value',{exact:true}).inputValue(),'75');assert.equal(await editor.getByLabel('Withdraw after value',{exact:true}).inputValue(),'25');
 await profileShot('desktop');await page.setViewportSize({width:390,height:844});
 assert(await editor.locator('body').evaluate(el=>el.scrollWidth<=el.clientWidth+1),'Profile editor fits portrait without horizontal overflow');await profileShot('phone','#strike-knobs');
 await editor.locator('#close-editor').click();await dialog.waitFor({state:'hidden'});await page.setViewportSize({width:1280,height:1000});
 // Keyboard-only editing uses the same panel, and Cancel discards changes.
 await key.focus();await key.press('Control+Enter');await dialog.waitFor();
 await editor.getByLabel('X position value',{exact:true}).fill('30');await editor.getByLabel('X position value',{exact:true}).press('Tab');
 await editor.locator('#close-editor').click();await editor.locator('#confirm-discard').click();await dialog.waitFor({state:'hidden'});
 await key.click({modifiers:['Control']});await dialog.waitFor();assert.equal(await editor.getByLabel('X position value',{exact:true}).inputValue(),'88');
 await editor.locator('#close-editor').click();await dialog.waitFor({state:'hidden'});
 // The main 2D surface also supports right-click audition.
 await page.evaluate(()=>window.peak=0);await page.locator('.gesture-dock .surface-map').click({button:'right'});await page.waitForFunction(()=>window.peak>1e-6);
 // Set a non-default rack pose, then preserve it through two rotations + reload.
 if(await page.locator('.focus-bell').getAttribute('aria-pressed')==='true')await page.locator('.focus-bell').click();
 await page.locator('.camera-settings>summary').click();await page.getByRole('button',{name:'Orbit right',exact:true}).click();await page.getByRole('button',{name:'Zoom in',exact:true}).click();await page.keyboard.press('Escape');
 const camera=()=>page.evaluate(()=>JSON.parse(localStorage.getItem('foundry-html-camera-v1')));
 const scene=await page.locator('.stage-canvas').boundingBox();await page.mouse.move(scene.x+scene.width/2,scene.y+scene.height/2);await page.keyboard.down('Shift');await page.mouse.down({button:'middle'});await page.mouse.move(scene.x+scene.width/2+30,scene.y+scene.height/2+20,{steps:4});await page.mouse.up({button:'middle'});await page.keyboard.up('Shift');
 await page.waitForTimeout(500);const saved=(await camera()).landscape;assert(saved.rack);assert(Math.abs(saved.x)>4&&Math.abs(saved.y)>4,'Camera includes native pan in pixel units');
 for(const width of [390,752]){
  await page.setViewportSize({width,height:1000});await page.waitForFunction(()=>document.querySelector('.focus-bell').getAttribute('aria-pressed')==='true');
  assert.deepEqual((await camera()).landscape,saved);
  const square=await page.locator('.gesture-dock .surface-map').boundingBox();assert(Math.abs(square.width-square.height)<1,'Portrait audition map stays square');assert.equal(await page.locator('.gesture-knobs .knob-face').count(),0,'Retired gesture/grip knobs stay absent in portrait');
  await variation.click();const popup=await page.locator('.gesture-dock .surface-popover').boundingBox();assert(popup.x>=0&&popup.x+popup.width<=width&&popup.y>=0&&popup.y+popup.height<=1000,'Variation popup fits portrait');await close.click();
  await page.setViewportSize({width:1280,height:1000});await page.waitForFunction(()=>document.querySelector('.focus-bell').getAttribute('aria-pressed')==='false');assert.deepEqual((await camera()).landscape,saved);
 }
 await page.reload();await page.locator('#start').click();await waitReady();await page.waitForTimeout(500);assert.deepEqual((await camera()).landscape,saved,'Camera survives a new run');
 await page.setViewportSize({width:390,height:844});await page.waitForFunction(()=>document.querySelector('.focus-bell').getAttribute('aria-pressed')==='true');await page.reload();await page.locator('#start').click();await waitReady();assert.equal(await page.locator('.focus-bell').getAttribute('aria-pressed'),'true');await page.setViewportSize({width:1280,height:1000});await page.waitForFunction(()=>document.querySelector('.focus-bell').getAttribute('aria-pressed')==='false');assert.deepEqual((await camera()).landscape,saved,'Portrait reload retains the previous landscape pose');
 console.log(JSON.stringify({searchNamesAndCategories:true,hoverTyping:true,modifierWheel:true,dismissiblePanels:true,nativeKeyConfiguration:true,steppedStrikeChoices:true,portraitAudition:true,cameraPersistence:true,portraitRestoration:true}));
};
