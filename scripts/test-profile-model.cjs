const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const html=fs.readFileSync(__dirname+'/../web/product-profile.html','utf8');
const blocks=[...html.matchAll(/<script([^>]*)>([\s\S]*?)<\/script>/g)].filter(m=>!m[1].includes('application/json'));
const scripts=blocks.map(m=>m[2]);
blocks.forEach((m,i)=>{if(/type=["']module["']/.test(m[1]))require('node:child_process').execFileSync(process.execPath,['--input-type=module','--check'],{input:m[2]});else new vm.Script(m[2],{filename:'inline-'+i+'.js'});});
const context=vm.createContext({});vm.runInContext(scripts[0],context);
const run=code=>vm.runInContext(code,context),copy=x=>JSON.parse(JSON.stringify(x));
const model=()=>run('createProfileModel()');
let checks=0;function test(name,fn){fn();checks++;console.log('PASS '+name);}
test('Every new control edits only its own stored quantity',()=>{
 const m=model();
 for(const [key,value]of Object.entries({action:'choke',angle:37,angleVar:16,gripMode:'hold',releaseDelay:120,gripRemaining:25,releaseCurve:'smooth',contactPoint:'shaft',glideSpeed:75,motionSpeed:150,motionDirection:123,followThrough:80,gripX:15,gripY:75,gripArea:20,rotation:90})){
  const before=copy(m.draft);m.edit(key,value);assert.deepEqual(copy(m.draft),{...before,[key]:value});
 }
});
test('Mode round trips preserve inactive controls',()=>{
 const m=model();m.edit('angle',28);m.edit('releaseDelay',80);m.edit('glideSpeed',64);m.edit('secondDelay',44);
 const before=copy(m.draft);for(const [key,temporary]of [['action','choke'],['gripMode','hold'],['gesture','double']]){m.edit(key,temporary);m.edit(key,before[key]);}
 assert.deepEqual(copy(m.draft),before);
});
test('Choke produces no strike, including no variation sampling',()=>{
 context.p={...copy(model().draft),action:'choke'};
 assert.deepEqual(copy(run('previewExecution(p,()=>{throw Error("Choke sampled strike controls")})')),{action:'choke',contacts:[]});
});
test('Grip hold, remaining fraction, delay and curves have separate meanings',()=>{
 context.p={...copy(model().draft),grip:80,gripMode:'release',release:200,releaseDelay:100,gripRemaining:25};
 assert.equal(run('gripAt(p,80,50)'),80);assert.equal(run('gripAt(p,80,200)'),50);assert.equal(run('gripAt(p,80,300)'),20);
 for(const curve of ['linear','exponential','smooth']){context.p.releaseCurve=curve;assert.equal(run('gripAt(p,80,100)'),80);assert.equal(run('gripAt(p,80,300)'),20);}
 context.p.gripMode='hold';assert.equal(run('gripAt(p,80,10000)'),80);
 context.p.gripMode='release';context.p.release=0;assert.equal(run('gripAt(p,80,100)'),20);
});
test('Retired technique switches cannot fabricate a second preview strike',()=>{
 const base={...copy(model().draft),xVar:0,yVar:0,grip:80,gripRemaining:25,releaseDelay:120,angle:32};
 context.p=base;const first=copy(run('previewExecution(p,()=>.5)'));
 for(const gesture of ['direct','glance','double']){
  context.p={...base,gesture,secondDelay:70,secondStrength:100};
  const preview=copy(run('previewExecution(p,()=>.5)'));
  assert.deepEqual(preview,first);assert.equal(preview.contacts.length,1);
 }
});
test('Motion and hand-contact edits preserve the strike anchor and other properties',()=>{
 const m=model();for(const [key,value] of Object.entries({motionSpeed:150,motionDirection:270,followThrough:60,gripX:30,gripY:75,gripArea:20})){
  const before=copy(m.draft);m.edit(key,value);assert.deepEqual(copy(m.draft),{...before,[key]:value});
 }
});
test('Angle variation is bounded without changing map or stored angle',()=>{
 context.p={...copy(model().draft),angle:50,angleVar:100,xVar:0,yVar:0};
 const before=copy(context.p),hit=copy(run('previewExecution(p,()=>.99)'));assert.equal(hit.angle,55);assert.deepEqual(hit.point,{x:64,y:9});assert.deepEqual(context.p,before);
});
test('Copy saves all new fields while preserving shared profile and other keys',()=>{
 const m=model(),bank=copy(m.data.profiles.mouth),routes=copy(m.data.bindings);m.edit('action','choke');m.edit('angle',38);m.edit('gripMode','hold');m.edit('secondDelay',40);
 const result=m.save('copy','Choke key');assert.equal(result.count,1);assert.deepEqual(copy(m.data.profiles.mouth),bank);assert.deepEqual(copy(m.data.bindings.slice(1)),routes.slice(1));assert.equal(m.draft.action,'choke');assert.equal(m.draft.angle,38);assert.equal(m.draft.secondDelay,40);assert.equal(m.dirty(),false);
 context.saved=copy(m.data);const reopened=run('createProfileModel(saved)');assert.deepEqual(copy(reopened.draft),copy(m.draft));
});
test('Shared save, cancel and reset handle new controls',()=>{
 const m=model();m.edit('angle',42);assert.equal(m.affected('shared').length,5);m.save('shared','');assert.equal(m.data.profiles.mouth.angle,42);m.edit('angle',18);m.cancel();assert.equal(m.draft.angle,42);m.reset();assert.equal(m.draft.angle,0);assert.equal(m.draft.action,'strike');assert.equal(m.dirty(),false);
});
test('Earlier saved mockup profiles migrate without losing values or copies',()=>{
 context.saved=run('JSON.parse(JSON.stringify(PROFILE_SEED))');context.saved.profiles.mouth.x=91;context.saved.profiles.custom={...copy(context.saved.profiles.mouth),id:'custom',name:'My old copy',grip:68};context.saved.bindings[0].profile='custom';
 const m=run('createProfileModel(saved)');assert.equal(m.draft.x,91);assert.equal(m.draft.grip,68);assert.equal(m.draft.angle,0);assert.equal(m.draft.gripMode,'release');assert.equal(m.draft.name,'My old copy');assert.equal(m.dirty(),false);
});
test('New profile isolates the current key in the existing layout',()=>{
 const m=model(),before=copy(m.data);m.edit('x',88);
 const options={createProfile:true,profileName:'Isolated hit'};
 assert.equal(m.affectedSetup(options).length,1);
 const saved=m.saveSetup(options);assert.equal(saved.count,1);assert.equal(m.layout,'Studio');assert.equal(m.draft.x,88);
 assert.deepEqual(copy(m.data.profiles.mouth),before.profiles.mouth);assert.deepEqual(copy(m.data.bindings.slice(1)),before.bindings.slice(1));
});
test('New layout and profile preserve every existing mapping and recipe',()=>{
 const m=model(),before=copy(m.data);m.edit('angle',32);
 const options={createProfile:true,createLayout:true,profileName:'New hit',layoutName:'Live set'};
 assert.equal(m.affectedSetup(options).length,1);m.saveSetup(options);
 assert.equal(m.layout,'Live set');assert.equal(m.draft.angle,32);
 assert.deepEqual(copy(m.data.bindings.slice(0,before.bindings.length)),before.bindings);
 for(const [id,p]of Object.entries(before.profiles))assert.deepEqual(copy(m.data.profiles[id]),p);
 assert.equal(m.data.bindings.filter(b=>b.layout==='Live set').length,5);
 assert.notEqual(m.data.bindings.find(b=>b.layout==='Live set'&&b.note===58).profile,'mouth');
 assert.equal(m.data.bindings.find(b=>b.layout==='Live set'&&b.note===60).profile,'mouth');
 context.saved=copy(m.data);const reloaded=run('createProfileModel(saved)');reloaded.selectLayout('Live set');assert.equal(reloaded.draft.angle,32);
});
test('New layout with Edit profile reports every shared key',()=>{
 const m=model();m.edit('x',82);const options={createLayout:true,layoutName:'Shared set'};
 assert.equal(m.affectedSetup(options).length,8);assert.equal(m.affectedSetup(options).filter(b=>b.current).length,1);
 const result=m.saveSetup(options);assert.equal(result.count,8);assert.equal(m.data.profiles.mouth.x,82);
 assert.equal(m.data.bindings.filter(b=>b.profile==='mouth').length,8);
});
test('Invalid create names never mutate layouts or profiles',()=>{
 const m=model(),before=copy(m.data);
 for(const options of [{createProfile:true,profileName:''},{createProfile:true,profileName:'MOUTH'},{createLayout:true,layoutName:'studio'},{createLayout:true,layoutName:' '},{createLayout:true,layoutName:'New layout',createProfile:true,profileName:'Body'}]){
  assert.ok(Object.keys(m.validateSetup(options)).length);assert.throws(()=>m.saveSetup(options));assert.deepEqual(copy(m.data),before);assert.equal(m.layout,'Studio');
 }
});
console.log(checks+' model checks; all executable inline scripts parse.');

test('Native context opens the actual key and retains empty layouts',()=>{
 context.saved={profiles:{p4:{...copy(model().draft),id:'p4',name:'Bend'}},layouts:['Empty'],bindings:[]};
 const m=run("createProfileModel(saved,{layout:'Empty',note:42,bell:2,profile:'p4'})");
 assert.equal(m.note,42);assert.equal(m.bell,2);assert.equal(m.draft.id,'p4');assert.equal(m.dirty(),false);
 assert(m.validateSetup({createLayout:true,layoutName:'Empty'}).layout);
 assert(m.validateSetup({createProfile:true,profileName:'a'.repeat(25)}).profile);
});

test('Bell reassignment follows audition payload, affected keys, and save',()=>{
 const m=model();const before=copy(m.data);m.setBell(2);assert.equal(m.bell,2);assert.equal(m.affected('copy')[0].bell,2);m.save('shared','');
 assert.equal(m.data.bindings.find(b=>b.layout===m.layout&&b.note===m.note).bell,2);assert.deepEqual(copy(m.data.bindings.slice(1)),before.bindings.slice(1));
});

test('Closing and opening share one pressure target and sequential times',()=>{
 context.p={...copy(model().draft),closeOn:1,closeDelay:20,closeTime:80,closeCurve:'linear',grip:80,gripMode:'release',releaseDelay:40,release:100,releaseCurve:'linear',gripRemaining:25};
 assert.equal(run('gripAt(p,80,10)'),0);assert.equal(run('gripAt(p,80,60)'),40);assert.equal(run('gripAt(p,80,120)'),80);assert.equal(run('gripAt(p,80,240)'),20);
 assert.equal(run('gripAt(p,80,60,20)'),50);context.p.gripMode='hold';assert.equal(run('gripAt(p,80,1000)'),80);
});
test('Withdrawal and closing fields survive isolated copy, cancel and recall',()=>{
 const m=model(),original=copy(m.data.profiles.mouth),fields={withdrawOn:1,withdrawDelay:25,withdrawAcceleration:150,closeOn:1,closeDelay:10,closeTime:75,closeCurve:'smooth'};
 for(const [key,value]of Object.entries(fields)){const before=copy(m.draft);m.edit(key,value);assert.deepEqual(copy(m.draft),{...before,[key]:value});}
 m.save('copy','Closing rebound');assert.deepEqual(copy(m.data.profiles.mouth),original);context.saved=copy(m.data);const reopened=run('createProfileModel(saved)');for(const [key,value]of Object.entries(fields))assert.equal(reopened.draft[key],value);
 m.edit('closeTime',200);m.cancel();assert.equal(m.draft.closeTime,75);
});
