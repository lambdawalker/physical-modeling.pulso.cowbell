// SPDX-License-Identifier: MIT
// Configure the native execution book; parameter IDs and defaults stay in C++.
import {icon} from './product-icons.js';
export function mountKeyConfig(root,view,action,on){
 const piano=root.querySelector('.piano'),strip=document.createElement('div'),track=document.createElement('div');
 strip.className='key-config-strip';strip.setAttribute('aria-label','Configure piano keys');track.className='key-config-track';strip.append(track);piano.before(strip);
 const buttons=[];let state,signature='',origin;
 for(const key of piano.querySelectorAll('button')){
  const b=document.createElement('button');b.type='button';b.className=key.classList.contains('black')?'config-black':'config-white';b.style.left=key.style.left;b.style.width=key.style.width;b.dataset.index=key.dataset.index;b.setAttribute('aria-haspopup','dialog');b.innerHTML=icon('tune');
  on(b,'click',()=>{origin=b;view.releaseKeyboard();action(20,Number(b.dataset.index));});track.append(b);buttons.push(b);
 }
 track.style.width=piano.querySelector('.piano-track').style.width;
 const scroll=()=>{if(strip.scrollLeft!==piano.scrollLeft)strip.scrollLeft=piano.scrollLeft;};on(piano,'scroll',scroll);on(strip,'scroll',()=>{if(piano.scrollLeft!==strip.scrollLeft)piano.scrollLeft=strip.scrollLeft;});scroll();
 const dialog=document.createElement('dialog');dialog.className='key-config-dialog';dialog.setAttribute('aria-labelledby','key-config-title');
 dialog.innerHTML=`<header><h2 id="key-config-title">Key configuration</h2><button class="key-close" aria-label="Close key configuration">×</button></header><div class="key-routing"><label>Keyboard layout<select data-setting="layout"></select></label><label>Bell<select data-setting="part"></select></label><label>Execution profile<select data-setting="profile"></select></label><label>Profile name<input data-setting="name" maxlength="12" pattern="[ -~]*" title="Up to 12 letters, numbers or punctuation (ASCII)"></label></div><p class="key-status" role="status"></p><div class="key-fields"></div><label class="key-input-mode">MIDI position control<select data-setting="mode"></select></label><p class="key-help">Profiles are shared by keys using the same execution. Copy to a free user profile before editing one key independently.</p><footer><button data-key-action="3">Copy to user profile</button><button data-key-action="1">Silence key</button><button data-key-action="0">Use default mapping</button><button class="key-reset">Reset profile…</button><span class="key-reset-confirm" hidden>Reset this shared profile? <button data-key-action="2">Reset</button><button class="key-reset-cancel">Cancel</button></span></footer>`;
 root.append(dialog);
 const $=s=>dialog.querySelector(s),input=n=>$(`[data-setting="${n}"]`);
 const options=(select,labels)=>{const wanted=JSON.stringify(labels);if(select.dataset.options===wanted)return;select.replaceChildren(...labels.map((v,i)=>new Option(v,i)));select.dataset.options=wanted;};
 options(input('layout'),['Studio','Rock','Cha-cha','Salsa','Timba']);options(input('mode'),['Switches','Bipolar','Separate']);
 const close=()=>{action(20,-1);dialog.close();origin?.focus({preventScroll:true});};
 on($('.key-close'),'click',close);on(dialog,'cancel',e=>{e.preventDefault();close();});
 let outside=false;on(dialog,'pointerdown',e=>{outside=e.target===dialog&&outsideRect(e);});on(dialog,'click',e=>{if(outside&&e.target===dialog&&outsideRect(e))close();outside=false;});
 function outsideRect(e){const r=dialog.getBoundingClientRect();return e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom;}
 for(const name of ['part','profile'])on(input(name),'change',()=>action(21,Number(input('part').value),Number(input('profile').value)));
 for(const [name,id]of [['layout',0],['mode',1]])on(input(name),'change',()=>action(22,id,Number(input(name).value)));
 on(input('name'),'change',()=>{if(!input('name').reportValidity())return;const text=input('name').value;for(let i=0;i<4;i++){let word=0;for(let j=0;j<3;j++)word|=(text.charCodeAt(i*3+j)||0)<<(j*8);action(25,i,word);}});
 for(const b of dialog.querySelectorAll('[data-key-action]'))on(b,'click',()=>{action(23,Number(b.dataset.keyAction));$('.key-reset-confirm').hidden=true;});
 on($('.key-reset'),'click',()=>{$('.key-reset-confirm').hidden=false;$('.key-reset-confirm button').focus();});on($('.key-reset-cancel'),'click',()=>{$('.key-reset-confirm').hidden=true;$('.key-reset').focus();});
 const names=['Gesture','Surface','X position','Y position','X variation','Y variation','Variation shape','Pressure','Release (ms)','Variation rotation (°)','Pressure variation (%)'];
 function update(layout){
  for(const label of view.piano()){const b=buttons[label.index];if(b){const text=`Configure MIDI ${label.midi}${label.stroke?', '+label.stroke:''}`;if(b.getAttribute('aria-label')!==text)b.setAttribute('aria-label',text);}}
  if(!layout.key){if(dialog.open)dialog.close();signature='';return;}
  state=layout.key;const next=JSON.stringify([state.note,state.part,state.profile,state.fields.map(f=>f.choices)]);
  if(next!==signature){signature=next;$('.key-reset-confirm').hidden=true;$('.key-fields').replaceChildren();
   state.fields.forEach((field,i)=>{const label=document.createElement('label');label.textContent=names[i];const control=document.createElement(field.choices.length||i===6?'select':'input');control.dataset.field=i;
    if(control.tagName==='SELECT')options(control,i===6?['Ellipse','Rectangle']:field.choices);else{control.type='number';control.min=0;control.max=field.max;control.step=1;}
    control.onchange=()=>{if(control.reportValidity())action(24,i,Number(control.value));};label.append(control);$('.key-fields').append(label);
   });
  }
  $('#key-config-title').textContent=`MIDI ${state.note} · Key configuration`;
  options(input('part'),Array.from({length:layout.count},(_,i)=>`Bell ${i+1}`));options(input('profile'),state.profiles);
  for(const name of ['layout','part','profile','name','mode'])if(document.activeElement!==input(name))input(name).value=state[name];
  for(const c of dialog.querySelectorAll('[data-field]'))if(c!==document.activeElement)c.value=state.fields[c.dataset.field].value;
  $('.key-status').textContent=state.full?'No free user profiles. Choose an existing profile to edit.':state.route===1?'This key is silent.':state.route===0?'Using the default keyboard mapping.':'Custom key mapping.';
  if(!dialog.open)dialog.showModal();
 }
 return {update,dispose(){dialog.close();dialog.remove();strip.remove();}};
}
