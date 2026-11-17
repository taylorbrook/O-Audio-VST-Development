const S=require('/Users/taylorbrook/Dev/VST-development/scripts/serve-ui.js');
(async()=>{const pw=S.resolvePlaywright();const b=S.buildRoot('O-ParametricEQ');const srv=await S.serve(b.root);
const br=await pw.chromium.launch();const p=await br.newPage({viewport:{width:960,height:600}});
const errs=[];p.on('pageerror',e=>errs.push(e.message));
await p.goto(`http://127.0.0.1:${srv.port}/`);await p.waitForFunction(()=>window.__stubStates&&window.__setLanguage);
const ev=(f,a)=>p.evaluate(f,a);
await ev(()=>{const S=window.__stubStates;const real=(n,s,e,v)=>{const st=S.sliders.get(n);Object.assign(st.properties,{start:s,end:e,skew:1});st.scaledValue=v;};
 real('b01_dyn_threshold',-60,0,-30);real('b01_dyn_range',-30,30,0);real('b01_gain',-30,30,0);real('gain_scale',0,200,100);
 S.toggles.get('b01_enabled').setValue(true);document.querySelector('#chips .chip[data-b="1"]').click();});
await p.waitForTimeout(100);
const txt=()=>ev(()=>({thr:document.getElementById('field-dyn_threshold').textContent, aria:document.getElementById('field-dyn_threshold').getAttribute('aria-valuetext'), auto:document.getElementById('btn-dyn-auto').getAttribute('aria-pressed'), raw:window.__stubStates.sliders.get('b01_dyn_threshold').getScaledValue()}));
console.log('initial', await txt());
await p.click('#btn-dyn-auto'); await p.waitForTimeout(50); console.log('auto on', await txt());
// typed entry +6 rel -> raw -24
await p.click('#field-dyn_threshold'); await p.waitForTimeout(400);
console.log('entry opens at', await ev(()=>{const i=document.querySelector('#field-dyn_threshold input');return i&&i.value;}));
await p.keyboard.press('Meta+A'); await p.keyboard.type('+6'); await p.keyboard.press('Enter'); await p.waitForTimeout(80);
console.log('typed +6 rel', await txt());
await ev(()=>window.__setLanguage('fr')); await p.waitForTimeout(50); console.log('fr', await txt());
await ev(()=>window.__setLanguage('en'));
await p.click('#btn-dyn-auto'); await p.waitForTimeout(50); console.log('auto off', await txt(), 'unit i18n attr', await ev(()=>document.querySelector('#field-dyn_threshold .u').dataset.i18n||'none'));
await ev(()=>window.__setLanguage('fr')); await p.waitForTimeout(50); console.log('fr after off', await txt()); await ev(()=>window.__setLanguage('en'));
// drag range field up 40 px
const bx=await (await p.$('#field-dyn_range')).boundingBox();
await p.mouse.move(bx.x+bx.width/2,bx.y+bx.height/2);await p.mouse.down();await p.mouse.move(bx.x+bx.width/2,bx.y-40,{steps:8});await p.mouse.up();await p.waitForTimeout(50);
console.log('range after drag', await ev(()=>[document.getElementById('field-dyn_range').textContent, window.__stubStates.sliders.get('b01_dyn_range').getScaledValue().toFixed(2)]));
// gainless: Low Cut -> toggle inert
await ev(()=>window.__stubStates.combos.get('b01_type').setChoiceIndex(3)); await p.waitForTimeout(50);
const before=await ev(()=>window.__stubStates.toggles.get('b01_dyn_auto').getValue());
await p.click('#btn-dyn-auto',{force:true}); await p.waitForTimeout(50);
console.log('gainless: auto click inert', before===await ev(()=>window.__stubStates.toggles.get('b01_dyn_auto').getValue()), await ev(()=>[...document.querySelectorAll('#dyn-row .field')].map(e=>e.className+':'+e.textContent).join(' | ')));
await ev(()=>window.__stubStates.combos.get('b01_type').setChoiceIndex(0));
// delete then chip re-create keeps dyn
const rangeBefore=await ev(()=>window.__stubStates.sliders.get('b01_dyn_range').getScaledValue());
await p.click('#btn-delete'); await p.waitForTimeout(50);
console.log('after delete range', await ev(()=>window.__stubStates.sliders.get('b01_dyn_range').getScaledValue())===rangeBefore);
await p.click('#chips .chip[data-b="1"]'); await p.waitForTimeout(50);
console.log('chip re-create keeps range', await ev(()=>window.__stubStates.sliders.get('b01_dyn_range').getScaledValue())===rangeBefore);
// plot-click create of a fresh band resets its dyn params (paramDefaults stubbed)
await ev(()=>{const S=window.__stubStates;for(const k of ['dyn_range','dyn_threshold','dyn_attack','dyn_release']){const st=S.sliders.get('b02_'+k);st.scaledValue=0.7;} S.toggles.get('b02_dyn_auto').setValue(true);});
console.log('fresh-create path needs getParameterDefaults; stub returns', await ev(()=>typeof paramDefaults));
console.log('errors', errs);
await br.close();await srv.close();})();
