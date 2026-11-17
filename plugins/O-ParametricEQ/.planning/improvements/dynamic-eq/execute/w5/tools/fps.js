// Informal E-fps reading (5.2): 24 bands x 8 sections each (192, the 3.3 E-fps load),
// 1600 x 1000, Pre+Post analyzer frames + eqSections at 60 Hz, 5 s.
// mode static: the 0.11.0 packets. mode dyn: every band armed, span + live (8 + 8 more
// sections each), the live offset moving every frame (ring solid, live curve repaints).
const S=require('/Users/taylorbrook/Dev/VST-development/scripts/serve-ui.js');
const repo=process.argv[2]||'/Users/taylorbrook/Dev/VST-development';
(async()=>{const pw=S.resolvePlaywright();const b=S.buildRoot('O-ParametricEQ',{repoRoot:repo});const srv=await S.serve(b.root);
const br=await pw.chromium.launch();
for (const mode of ['static','dyn','static','dyn']) {
 const p=await br.newPage({viewport:{width:1600,height:1000}});
 await p.addInitScript(()=>{const raf=window.requestAnimationFrame.bind(window);window.__cb=[];window.__ts=[];
   window.requestAnimationFrame=(f)=>raf((ts)=>{const t0=performance.now();f(ts);window.__cb.push(performance.now()-t0);});});
 await p.goto(`http://127.0.0.1:${srv.port}/`);await p.waitForFunction(()=>window.__stubStates&&window.__setLanguage);
 await p.evaluate(()=>document.fonts.ready);
 const r=await p.evaluate(async(mode)=>{const S=window.__stubStates,id=(b,k)=>'b'+String(b).padStart(2,'0')+'_'+k;
  const g=S.sliders.get('gain_scale');Object.assign(g.properties,{start:0,end:200,skew:1});g.scaledValue=100;
  for(let b=1;b<=24;b++){S.toggles.get(id(b,'enabled')).setValue(true);const f=S.sliders.get(id(b,'freq'));f.scaledValue=30*Math.pow(600,(b-1)/23);f.valueChangedEvent.callListeners();
    const gs=S.sliders.get(id(b,'gain'));Object.assign(gs.properties,{start:-30,end:30,skew:1});gs.scaledValue=(b%5)-2;gs.valueChangedEvent.callListeners();}
  document.querySelector('#seg-analyzer button[data-v="3"]').click();
  document.querySelector('#chips .chip[data-b="12"]').click();
  const fsr=48000;const des=(f,db)=>{const A=Math.pow(10,db/40/8),g=Math.tan(Math.PI*f/fsr);const s=[];for(let i=0;i<8;i++)s.push([g,1/(1.2*A),1,A/1.2,1]);return s;};
  const pk=(b,t)=>{const f=30*Math.pow(600,(b-1)/23),gn=(b%5)-2;const o={band:b,type:0,placement:0,active:true,sections:des(f,gn),onePoles:[]};
    if(mode==='dyn'){const live=-6*(0.5+0.5*Math.sin(t*6+b));o.dyn={armed:true,rangeDb:-9,liveDb:live,auto:false};o.spanSections=des(f,gn-9);o.spanOnePoles=[];o.liveSections=des(f,gn+live);o.liveOnePoles=[];}
    return o;};
  const an=()=>Array.from({length:256},(_,i)=>Math.round(-300-200*Math.random()-i));
  const ivs=[];let last=0;const t0=performance.now();window.__cb.length=0;
  await new Promise((res)=>{const tick=()=>{const t=(performance.now()-t0)/1000;
     window.__stubEmit('eqSections',{sampleRate:fsr,bands:Array.from({length:24},(_,i)=>pk(i+1,t))});
     window.__stubEmit('analyzerPre',an());window.__stubEmit('analyzerPost',an());
     if(t<5) setTimeout(tick,16.67); else res();};tick();});
  const cb=window.__cb.slice(10).sort((a,b)=>a-b);const q=(a,x)=>a[Math.min(a.length-1,Math.floor(x*a.length))];
  return {frames:cb.length, cbMedian:q(cb,0.5).toFixed(2), cbP99:q(cb,0.99).toFixed(2), cbMax:cb[cb.length-1].toFixed(2)};
 },mode);
 console.log(mode.padEnd(7), JSON.stringify(r)); await p.close(); }
await br.close();await srv.close();})();
