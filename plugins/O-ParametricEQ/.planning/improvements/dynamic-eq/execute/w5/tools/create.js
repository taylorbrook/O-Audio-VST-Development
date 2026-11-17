const S=require('/Users/taylorbrook/Dev/VST-development/scripts/serve-ui.js');
(async()=>{const pw=S.resolvePlaywright();const b=S.buildRoot('O-ParametricEQ');const srv=await S.serve(b.root);
const br=await pw.chromium.launch();const p=await br.newPage({viewport:{width:960,height:600}});
await p.addInitScript(()=>{let o;Object.defineProperty(window,'__stubOverrides',{configurable:true,get(){return o;},set(v){const d={};for(let b=1;b<=24;b++){const id=k=>'b'+String(b).padStart(2,'0')+'_'+k;Object.assign(d,{[id('q')]:1,[id('gain')]:0,[id('freq')]:1000,[id('dyn_range')]:0,[id('dyn_threshold')]:-30,[id('dyn_attack')]:10,[id('dyn_release')]:150});}
  v.natives=Object.assign(v.natives||{},{getParameterDefaults:d});o=v;}});});
await p.goto(`http://127.0.0.1:${srv.port}/`);await p.waitForFunction(()=>window.__stubStates&&window.__setLanguage);await p.waitForTimeout(200);
const ev=(f,a)=>p.evaluate(f,a);
await ev(()=>{const S=window.__stubStates;const set=(n,s,e,v)=>{const st=S.sliders.get(n);Object.assign(st.properties,{start:s,end:e,skew:1});st.scaledValue=v;};
 set('b01_dyn_range',-30,30,-12);set('b01_dyn_threshold',-60,0,-20);set('b01_dyn_attack',0.1,500,2);set('b01_dyn_release',5,5000,40);set('b01_gain',-30,30,0);set('gain_scale',0,200,100);S.toggles.get('b01_dyn_auto').setValue(true);});
const before=window=>0;
const c=await (await p.$('#curve')).boundingBox(); window_calls0=await ev(()=>window.__stubNativeCalls.length);
await p.mouse.click(c.x+c.width*0.5,c.y+c.height*0.4); await p.waitForTimeout(100);
console.log('plot-create band 1 dyn after:', await ev(()=>{const S=window.__stubStates;return ['dyn_range','dyn_threshold','dyn_attack','dyn_release'].map(k=>k+'='+S.sliders.get('b01_'+k).getScaledValue().toFixed(2)).join(' ')+' auto='+S.toggles.get('b01_dyn_auto').getValue()+' enabled='+S.toggles.get('b01_enabled').getValue();}));
await br.close();await srv.close();})();
