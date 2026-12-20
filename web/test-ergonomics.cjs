// SPDX-License-Identifier: MIT
// Called by the real-engine layout test, including its CI browser run.
const assert=require('node:assert/strict');
module.exports=async function ergonomics(page){
 await require('./test-camera.cjs')();
 const waitReady=()=>page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
 await page.setViewportSize({width:1280,height:1000});
 if(await page.locator('.stage-collapsed').count())await page.getByRole('button',{name:'Expand 3D view'}).click();
 const search=page.getByRole('searchbox',{name:'Find a parameter'}),cards=page.locator('.controls-panel .knob');
 await page.getByRole('combobox',{name:'More control groups'}).selectOption('FX');const fx=await cards.evaluateAll(nodes=>nodes.map(n=>n.dataset.base));assert(fx.length>0);
 await page.getByRole('button',{name:'All',exact:true}).click();await cards.first().hover();await page.keyboard.type('FX');assert.equal(await search.inputValue(),'FX');assert.deepEqual(await cards.evaluateAll(nodes=>nodes.map(n=>n.dataset.base)),fx,'Typing over knobs searches FX category');
 await search.press('Escape');assert.equal(await search.inputValue(),'');
 await search.press('Tab');await page.getByRole('button',{name:'Shell',exact:true}).hover();await page.keyboard.type('shell');assert.equal(await search.inputValue(),'shell');assert(await cards.count()>7,'Category search includes other bells');
 await page.getByRole('button',{name:'Clear knob search'}).click();assert.equal(await search.inputValue(),'');assert(await page.getByRole('button',{name:'Clear knob search'}).isDisabled());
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
 // The piano configuration button changes the execution book in the real WAM.
 await page.locator('.key-config-track button[data-index="100"]').focus();await page.waitForFunction(()=>document.querySelector('.key-config-strip').scrollLeft===document.querySelector('.piano').scrollLeft);
 const key=page.locator('.key-config-track button[data-index="60"]');await key.scrollIntoViewIfNeeded();await key.click();const dialog=page.locator('.key-config-dialog');assert(await dialog.isVisible());
 await page.evaluate(async()=>window.keyBefore=await testNode.getParameterValues(false));await dialog.locator('[data-setting="part"]').selectOption('1');await dialog.locator('[data-setting="profile"]').selectOption('2');
 await page.waitForFunction(async()=>Object.entries(await testNode.getParameterValues(false)).some(([id,p])=>p.value!==keyBefore[id].value));
 const changed=await page.evaluate(async()=>Object.entries(await testNode.getParameterValues(false)).filter(([id,p])=>p.value!==keyBefore[id].value).map(([id,p])=>[id,p.value]));assert(changed.some(([,v])=>v===20),'Routes key to bell 2 / execution 2 in the native book');
 await dialog.getByRole('button',{name:'Copy to user profile'}).click();assert(Number(await dialog.locator('[data-setting="profile"]').inputValue())>=8);
 await dialog.locator('[data-field="2"]').fill('88');await dialog.locator('[data-field="2"]').press('Tab');
 await dialog.locator('[data-setting="name"]').fill('My hit');await dialog.locator('[data-setting="name"]').press('Tab');
 await page.getByRole('button',{name:'Close key configuration'}).click();await key.click();assert.equal(await dialog.locator('[data-field="2"]').inputValue(),'88');assert.equal(await dialog.locator('[data-setting="name"]').inputValue(),'My hit');
 await dialog.getByRole('button',{name:'Silence key'}).click();assert.match(await dialog.locator('.key-status').textContent(),/silent/);await dialog.getByRole('button',{name:'Use default mapping'}).click();assert.match(await dialog.locator('.key-status').textContent(),/default/);await page.keyboard.press('Escape');assert(!(await dialog.isVisible()));
 // Set a non-default rack pose, then preserve it through two rotations + reload.
 if(await page.locator('.focus-bell').getAttribute('aria-pressed')==='true')await page.locator('.focus-bell').click();
 await page.locator('.camera-settings>summary').click();await page.getByRole('button',{name:'Orbit right',exact:true}).click();await page.getByRole('button',{name:'Zoom in',exact:true}).click();await page.keyboard.press('Escape');
 const camera=()=>page.evaluate(()=>JSON.parse(localStorage.getItem('foundry-html-camera-v1')));
 const scene=await page.locator('.stage-canvas').boundingBox();await page.mouse.move(scene.x+scene.width/2,scene.y+scene.height/2);await page.keyboard.down('Shift');await page.mouse.down({button:'middle'});await page.mouse.move(scene.x+scene.width/2+30,scene.y+scene.height/2+20,{steps:4});await page.mouse.up({button:'middle'});await page.keyboard.up('Shift');
 await page.waitForTimeout(500);const saved=(await camera()).landscape;assert(saved.rack);assert(Math.abs(saved.x)>4&&Math.abs(saved.y)>4,'Camera includes native pan in pixel units');
 for(const width of [390,752]){
  await page.setViewportSize({width,height:1000});await page.waitForFunction(()=>document.querySelector('.focus-bell').getAttribute('aria-pressed')==='true');
  assert.deepEqual((await camera()).landscape,saved);
  const square=await page.locator('.gesture-knobs .knob-face').boundingBox();assert(Math.abs(square.width-square.height)<1,'Portrait gesture face stays square');
  await variation.click();const popup=await page.locator('.variation-popover').boundingBox();assert(popup.x>=0&&popup.x+popup.width<=width&&popup.y>=0&&popup.y+popup.height<=1000,'Variation popup fits portrait');await close.click();
  await page.setViewportSize({width:1280,height:1000});await page.waitForFunction(()=>document.querySelector('.focus-bell').getAttribute('aria-pressed')==='false');assert.deepEqual((await camera()).landscape,saved);
 }
 await page.reload();await page.locator('#start').click();await waitReady();await page.waitForTimeout(500);assert.deepEqual((await camera()).landscape,saved,'Camera survives a new run');
 await page.setViewportSize({width:390,height:844});await page.waitForFunction(()=>document.querySelector('.focus-bell').getAttribute('aria-pressed')==='true');await page.reload();await page.locator('#start').click();await waitReady();assert.equal(await page.locator('.focus-bell').getAttribute('aria-pressed'),'true');await page.setViewportSize({width:1280,height:1000});await page.waitForFunction(()=>document.querySelector('.focus-bell').getAttribute('aria-pressed')==='false');assert.deepEqual((await camera()).landscape,saved,'Portrait reload retains the previous landscape pose');
 console.log(JSON.stringify({searchNamesAndCategories:true,hoverTyping:true,modifierWheel:true,dismissiblePanels:true,nativeKeyConfiguration:true,portraitKnob:true,cameraPersistence:true,portraitRestoration:true}));
};
