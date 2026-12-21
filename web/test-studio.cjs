// SPDX-License-Identifier: MIT
// Real browser + WAM regression checks, invoked by the production layout test.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
module.exports=async function studio(page){
 await page.setViewportSize({width:1280,height:1000});
 await page.getByRole('button',{name:/Select bell 1:/}).click();
 const screenshot=async name=>{if(!process.env.SCREENSHOT_DIR)return;fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.locator('.controls-scroll').screenshot({path:path.join(process.env.SCREENSHOT_DIR,`studio-${name}.png`)});};
 const metadata=await page.evaluate(()=>testNode.editorRequest('presentation'));
 const id=symbol=>Object.keys(metadata).find(id=>metadata[id].symbol===symbol);
 const read=parameter=>page.evaluate(async id=>(await testNode.getParameterValues(false,id))[id]?.value,parameter);
 const panel=page.getByRole('region',{name:'Studio',exact:true});
 const search=page.getByRole('searchbox',{name:'Find a parameter'});
 const assertVisiblePolicy=async()=>{
  const ids=await page.locator('.controls-panel [data-parameter],.controls-panel .knob[data-base]').evaluateAll(nodes=>nodes.map(el=>el.dataset.parameter||el.dataset.base));
  for(const key of ids)assert(metadata[key]&&!metadata[key].hidden&&!metadata[key].readOnly,`Internal parameter ${key} leaked into the UI`);
 };
 for(const query of ['Execution editor data','Spectrum 1','variation CC','Fit 1']){await search.fill(query);assert.equal(await page.locator('.controls-panel .knob').count(),0,query+' must not be a search result');}
 await search.press('Escape');await assertVisiblePolicy();
 await page.getByRole('button',{name:'Model',exact:true}).click();await panel.waitFor();
 assert.equal(await panel.getByRole('tab').count(),5);assert.equal(await panel.getByRole('tab',{name:'Bodies'}).getAttribute('aria-selected'),'true');
 await assertVisiblePolicy();
 const tabColor=name=>panel.getByRole('tab',{name,exact:true}).evaluate(el=>getComputedStyle(el).backgroundColor);
 assert.notEqual(await tabColor('Bodies'),await tabColor('Contact'),'Selected Studio tabs retain the theme highlight');
 const radiation=panel.getByRole('button',{name:'Radiation',exact:true}),originalColor=await radiation.evaluate(el=>getComputedStyle(el).backgroundColor);await radiation.click();
 await page.waitForFunction(color=>[...document.querySelectorAll('.studio-toggle')].some(el=>el.textContent==='Radiation'&&getComputedStyle(el).backgroundColor!==color),originalColor);await radiation.click();
 const dialStyle=await panel.locator('.dial').first().evaluate(el=>{const s=getComputedStyle(el);return {padding:s.padding,border:s.borderTopWidth,background:s.backgroundColor};});
 assert.deepEqual(dialStyle,{padding:'0px',border:'0px',background:'rgba(0, 0, 0, 0)'},'Studio knobs keep the shared dial styling');
 await screenshot('bodies-desktop');
 const pad=panel.getByRole('group',{name:/Auxiliary pad position/});const area=await pad.boundingBox();
 await page.mouse.click(area.x+area.width*.25,area.y+area.height*.7);
 await page.waitForFunction(async({x,y})=>{const v=await testNode.getParameterValues(false,x,y);return Math.abs(v[x].value-25)<1&&Math.abs(v[y].value-70)<1;},{x:id('pulso_model_rest_x'),y:id('pulso_model_rest_y')});
 await pad.focus();await pad.press('ArrowRight');assert(Math.abs(await read(id('pulso_model_rest_x'))-26)<1);
 await panel.getByRole('tab',{name:'Contact',exact:true}).click();assert.equal(await panel.locator('.knob').count(),0,'Contact links to canonical controls without duplicate parameter owners');
 await panel.getByRole('button',{name:'Open Mallet controls'}).click();assert(!(await panel.isVisible()));await assertVisiblePolicy();
 await page.getByRole('button',{name:'Model',exact:true}).click();await panel.getByRole('tab',{name:'Player',exact:true}).click();
 await panel.getByRole('combobox',{name:'Player style'}).selectOption('1');await page.waitForFunction(async parameter=>(await testNode.getParameterValues(false,parameter))[parameter].value===1,id('pulso_model_style'));
 await panel.getByRole('combobox',{name:'Left touch'}).selectOption('2');await page.waitForFunction(async parameter=>(await testNode.getParameterValues(false,parameter))[parameter].value===2,id('pulso_model_left_touch'));
 await screenshot('player-desktop');
 const human=panel.getByRole('button',{name:'Humanize',exact:true});const before=await read(id('pulso_model_humanize'));await human.click();await page.waitForFunction(async({id,before})=>(await testNode.getParameterValues(false,id))[id].value!==before,{id:id('pulso_model_humanize'),before});
 await panel.getByRole('tab',{name:'Outputs',exact:true}).click();await panel.getByRole('button',{name:'Overhead',exact:true}).click();
 await page.waitForFunction(async()=>{const p=await testNode.getParameterValues(false,'32','33');return p['32'].value===90&&p['33'].value===18;});
 const wav=Buffer.alloc(44+1024);wav.write('RIFF');wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8);wav.writeUInt32LE(16,16);wav.writeUInt16LE(1,20);wav.writeUInt16LE(1,22);wav.writeUInt32LE(48000,24);wav.writeUInt32LE(96000,28);wav.writeUInt16LE(2,32);wav.writeUInt16LE(16,34);wav.write('data',36);wav.writeUInt32LE(1024,40);wav.writeInt16LE(24000,44);
 await panel.getByLabel('Import room impulse WAV').setInputFiles({name:'test-impulse.wav',mimeType:'audio/wav',buffer:wav});
 await page.waitForFunction(()=>document.querySelector('.studio-ir-status')?.textContent.includes('Loaded test-impulse.wav'));
 await screenshot('outputs-desktop');
 await panel.getByRole('tab',{name:'Inspect',exact:true}).click();
 const spectrum=panel.getByRole('button',{name:'Spectrum',exact:true});if(await spectrum.getAttribute('aria-pressed')!=='true')await spectrum.click();
 await page.locator('.gesture-dock').getByRole('button',{name:'Audition',exact:true}).click();
 await page.waitForFunction(()=>Number(document.querySelector('.studio-spectrum')?.dataset.level)>0.05&&Number(document.querySelector('.studio-peak')?.dataset.hz)>30);
 assert((await panel.locator('.spectrum-bars rect').evaluateAll(bars=>bars.filter(b=>Number(b.getAttribute('height'))>1).length))>1,'Live audio drives multiple spectrum bands');
 await screenshot('spectrum-desktop');
 await spectrum.click();await page.waitForFunction(()=>Number(document.querySelector('.studio-spectrum')?.dataset.level)===0);assert.match(await panel.locator('.studio-peak').textContent(),/off/i);
 const modes=panel.getByRole('button',{name:'Modes 3D',exact:true});if(await modes.getAttribute('aria-pressed')!=='true')await modes.click();
 await panel.locator('.studio-modes svg').scrollIntoViewIfNeeded();await page.waitForFunction(()=>document.querySelector('.mode-lines path')?.getAttribute('d')?.length>50);
 const paths=()=>panel.locator('.mode-lines').innerHTML();const initial=await paths();
 await page.waitForFunction(old=>document.querySelector('.mode-lines')?.innerHTML!==old,initial);
 await screenshot('modes-desktop');
 const modeBefore=await read(id('pulso_model_mode'));await panel.getByRole('button',{name:'Next mode'}).click();await page.waitForFunction(async({parameter,previous})=>(await testNode.getParameterValues(false,parameter))[parameter].value!==previous,{parameter:id('pulso_model_mode'),previous:modeBefore});
 await panel.locator('.studio-modes svg').scrollIntoViewIfNeeded();await modes.click();await page.waitForTimeout(150);const stopped=await paths();await page.waitForTimeout(150);assert.equal(await paths(),stopped,'Disabled mode animation holds a neutral shape');
 await modes.click();
 for(const [width,height]of [[320,844],[390,844],[844,390]]){
  await page.setViewportSize({width,height});
  for(const name of ['Bodies','Player','Outputs','Inspect']){await panel.getByRole('tab',{name,exact:true}).click();await assertVisiblePolicy();assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1),'Studio fits '+width+'×'+height);await screenshot(name.toLowerCase()+'-'+width+'x'+height);const last=panel.locator('button:not([hidden]),input:not([hidden]),select').last();await last.scrollIntoViewIfNeeded();const end=await last.boundingBox(),viewport=await page.locator('.controls-scroll').boundingBox();assert(end.y>=viewport.y-1&&end.y+end.height<=viewport.y+viewport.height+1,'Last Studio control is reachable');if(name==='Inspect'){await panel.locator('.studio-modes svg').scrollIntoViewIfNeeded();await page.waitForTimeout(90);await screenshot('mode-graph-'+width+'x'+height);}}
 }
 // Search over the structured panel uses visible controls and keeps the panel.
 await search.fill('execution editor');assert.equal(await page.locator('.controls-panel .knob').count(),0);assert(!(await panel.isVisible()));await search.press('Escape');assert(await panel.isVisible());
 await page.setViewportSize({width:1280,height:1000});
 const values=await page.evaluate(()=>testNode.getParameterValues(false));
 await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');
 await page.selectOption('#view','html');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');
 assert.deepEqual(await page.evaluate(()=>testNode.getParameterValues(false)),values,'Switching views retains Studio and hidden profile state');
 await page.getByRole('button',{name:'I/O',exact:true}).click();assert.equal(await panel.getByRole('tab',{name:'Outputs'}).getAttribute('aria-selected'),'true');
 await panel.getByRole('button',{name:'Close Studio',exact:true}).click();assert(!(await panel.isVisible()));
 console.log(JSON.stringify({studioPanels:true,hiddenStateFiltered:true,nativePresets:true,auxiliaryPad:true,impulseImport:true,liveSpectrum:true,animatedModes:true,mobileStudio:true,sharedState:true}));
};
