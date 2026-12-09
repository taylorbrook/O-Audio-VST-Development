import subprocess, sys, math, numpy as np
from scipy.optimize import minimize
GOLD = {  # v1.9.0 MID, I50, D0: (rms_db, thd) at L-24, L-12, L0   and I100
 'diode':       {50:[(-20.6506,1.899),(-10.3111,4.697),(-1.1448,7.785)], 100:[(-8.5826,5.885),(-0.5001,11.319),(2.8488,32.102)]},
 'tube':        {50:[(-19.4638,3.636),(-9.3021,8.416),(-2.2748,16.281)], 100:[(-7.3219,9.513),(-1.9308,26.963),(0.0501,39.914)]},
 'magnetic':    {50:[(-23.9922,1.426),(-12.0121,4.884),(-2.9999,10.897)],100:[(-11.8728,9.745),(-4.0023,15.925),(-1.2580,31.418)]},
 'transformer': {50:[(-18.0665,0.929),(-8.4912,9.277),(-2.8351,17.896)], 100:[(-5.5136,9.617),(-2.5151,33.554),(-2.0400,42.494)]},
}
def run(model, params, extra=()):
    cmd=['./proto','model='+model,'os=2','secs=0.6','win=0.2']+[f'{k}={v:.10g}' for k,v in params.items()]+list(extra)
    out=subprocess.run(cmd,capture_output=True,text=True).stdout
    rows=[]
    for line in out.splitlines():
        if line.startswith('#'): continue
        f=line.split('\t'); d={'id':f[0]}
        for x in f[1:-1]:
            k,v=x.split(' '); d[k]=float(v)
        rows.append(d)
    return rows
def cost(model, names, logs, fixed, wthd=1.0, i100=0.0, verbose=False):
    p=dict(fixed); p.update({n:math.exp(l) for n,l in zip(names,logs)})
    c=0
    for inten,wI in ((50,1.0),(100,i100)):
        if wI==0 and not verbose: continue
        rows=run(model,p,[f'intens={inten}'])
        for r,(g_r,g_t) in zip(rows,GOLD[model][inten]):
            c+=wI*((r['rms']-g_r)**2 + wthd*(8.686*math.log(max(r['thd'],1e-3)/g_t)/3)**2)
            if verbose: print(f"  I{inten} {r['id'].split('/')[3]:>5}: rms {r['rms']:8.3f} (v1.9 {g_r:8.3f}, {r['rms']-g_r:+.2f} dB)  thd {r['thd']:6.2f}% (v1.9 {g_t:6.2f})  h2 {r['h2']:.2f} h3 {r['h3']:.2f}  peak {r['peak']:.3f} it {r['it']:.2f}")
    return c
def fit(model, start, fixed={}, **kw):
    names=list(start); x0=[math.log(start[n]) for n in names]
    res=minimize(lambda l: cost(model,names,l,fixed,**kw), x0, method='Nelder-Mead', options={'xatol':1e-3,'fatol':1e-4,'maxiter':400})
    best={n:math.exp(l) for n,l in zip(names,res.x)}
    print(model, 'fit', {k:float(f'{v:.5g}') for k,v in best.items()}, 'fixed', fixed, 'cost %.3f'%res.fun)
    cost(model,names,res.x,fixed,verbose=True,**kw)
    return best
if __name__=='__main__':
    which=sys.argv[1]
    if which=='diode':
        fit('diode',{'Vs':0.25,'G':1.0})
        fit('diode',{'Vs':0.25,'G':1.0},{'nVt':0.0906})   # two diodes in series per leg
        fit('diode',{'Vs':0.25,'G':1.0,'nVt':0.0453,'R':2200})
    if which=='tube':
        fit('tube',{'Vs':3.0,'Go':0.02})
        fit('tube',{'Vs':3.0,'Go':0.02,'Rg':68e3})
        fit('tube',{'Vs':3.0,'Go':0.02,'Rg':68e3,'Rk1':1200})
    if which=='magnetic':
        fit('magnetic',{'a':0.4,'k':0.2,'c':0.5})
        fit('magnetic',{'a':0.4,'k':0.2,'c':0.5,'G':1.0})
        fit('magnetic',{'a':0.4,'k':0.2,'c':0.5},i100=0.5)
