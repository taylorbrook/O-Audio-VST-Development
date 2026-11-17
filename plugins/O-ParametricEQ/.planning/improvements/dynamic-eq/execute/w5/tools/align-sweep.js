const S=require('/Users/taylorbrook/Dev/VST-development/scripts/serve-ui.js');
(async()=>{const pw=S.resolvePlaywright();const b=S.buildRoot('O-ParametricEQ');const srv=await S.serve(b.root);
const br=await pw.chromium.launch();let worst=0;
for (let w=800; w<=1600; w+=37) for (const lang of ['en','fr','zh-Hans']) {
 const p=await br.newPage({viewport:{width:w,height:600}});await p.goto(`http://127.0.0.1:${srv.port}/`);await p.waitForFunction(()=>window.__stubStates&&window.__setLanguage);
 await p.evaluate(()=>{window.__stubStates.toggles.get('b01_enabled').setValue(true);document.querySelector('#chips .chip[data-b="1"]').click();});
 await p.evaluate(l=>window.__setLanguage(l),lang); await p.waitForTimeout(50);
 const d=await p.evaluate(()=>{const R=s=>document.getElementById(s).getBoundingClientRect();const pr=[['cell-type','cell-dyn-head'],['cell-freq','cell-dyn_threshold'],['cell-gain','cell-dyn_range'],['cell-q','cell-dyn_attack'],['cell-slope','cell-dyn_release']];
  let m=0;for(const[a,b]of pr){const A=R(a),B=R(b);m=Math.max(m,Math.abs(A.left-B.left),Math.abs(A.right-B.right));}
  const vr1=[...document.querySelectorAll('#strip > .vr')].map(e=>e.getBoundingClientRect().left), vr2=[...document.querySelectorAll('#dyn-row > .vr')].map(e=>e.getBoundingClientRect().left);
  for(let i=0;i<2;i++) m=Math.max(m,Math.abs(vr1[i]-vr2[i])); return m;});
 worst=Math.max(worst,d); if(d>0.01) console.log('MISALIGN',w,lang,d); await p.close(); }
console.log('sweep 800..1600 step 37, en/fr/zh: worst edge delta',worst);await br.close();await srv.close();})();
