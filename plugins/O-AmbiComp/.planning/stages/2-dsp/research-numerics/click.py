import numpy as np
fs=48000; n=int(fs*2.0); t=np.arange(n)/fs; ev=fs  # event at 1 s
def ramp(v0,v1,ms):
    r=np.full(n,float(v1)); L=int(round(ms*1e-3*fs))
    r[:ev]=v0
    if L>0: r[ev:ev+L]=v0+(v1-v0)*(np.arange(1,L+1)/L)
    return r
def render(P0,P1,snap=False,f0=220.0,amp=1.0):
    # P: dict T,R,k,M(dB),mix,byp,lim,mode(0 rms 1 peak),att,rel
    ms=lambda m:0 if snap else m
    x=amp*np.sin(2*np.pi*f0*t)
    T=ramp(P0['T'],P1['T'],ms(20)); R=ramp(P0['R'],P1['R'],ms(20)); k=ramp(P0['k'],P1['k'],ms(20))
    Mg=lambda P:10**((P['M']+(-P['T']*(1-1/P['R'])*0.5 if P.get('auto') else 0))/20)
    M=ramp(Mg(P0),Mg(P1),ms(20)); mix=ramp(P0['mix'],P1['mix'],ms(20)); b=ramp(P0['b'],P1['b'],ms(10)); a=ramp(P0['a'],P1['a'],ms(20)); md=ramp(P0['mode'],P1['mode'],ms(20))
    e=x*x; arms=1-np.exp(-1/(0.010*fs)); eb=0.0; env=-60.0; G=np.empty(n)
    for i in range(n):
        eb+=(e[i]-eb)*arms
        fl=min(-60.0,T[i]-k[i]/2)
        Lr=max(10*np.log10(max(eb,1e-30)),fl); Lp=max(10*np.log10(max(e[i],1e-30)),fl)
        L=Lr+(Lp-Lr)*md[i]
        P=P0 if i<ev else P1
        aa=1-np.exp(-1/(P['att']*1e-3*fs)); ar=1-np.exp(-1/(P['rel']*1e-3*fs))
        env+=(L-env)*(aa if L>env else ar)
        xx=env-T[i]; kk=k[i]; RR=R[i]
        if kk<=1e-6: gr=xx-xx/RR if xx>0 else 0.0
        elif xx<-kk/2: gr=0.0
        elif xx>kk/2: gr=xx-xx/RR
        else: gr=(1-1/RR)*(xx+kk/2)**2/(2*kk)
        gm=(1-mix[i])+mix[i]*10**(-gr/20)*M[i]
        g=gm*(1+a[i]*(0.35-1))      # limiter stand-in: constant g_l = 0.35 (9 dB)
        G[i]=1+b[i]*(g-1)
    return x*G,G
def kappa(y,t0,t1,F=240):
    best=0
    for f in range(int(t0*fs),int(t1*fs)-F,F):
        fr=y[f-1:f+F+1]; rms=np.sqrt(np.mean(fr[1:-1]**2))
        if rms<1e-4: continue
        best=max(best,np.abs(fr[2:]-2*fr[1:-1]+fr[:-2]).max()/rms)
    return best
base=dict(T=-18,R=3,k=6,M=0,mix=1,b=1,a=0,mode=0,att=10,rel=120)
def E(**kw): d=dict(base); d.update(kw); return d
events=[("threshold -18 -> -60",E(),E(T=-60)),("threshold -60 -> 0",E(T=-60),E(T=0)),
 ("ratio 3 -> 20",E(),E(R=20)),("ratio 20 -> 1",E(R=20),E(R=1)),("knee 6 -> 20",E(),E(k=20)),("knee 20 -> 0",E(k=20),E(k=0)),
 ("makeup 0 -> +24",E(),E(M=24)),("makeup +24 -> -12",E(M=24),E(M=-12)),("auto makeup off -> on (T -40, R 10)",E(T=-40,R=10),E(T=-40,R=10,auto=1)),
 ("mix 100 -> 0",E(),E(mix=0)),("mix 0 -> 100",E(mix=0),E()),("bypass off -> on (10 ms)",E(),E(b=0)),("bypass on -> off (10 ms)",E(b=0),E()),
 ("limiter off -> on (9 dB stand-in)",E(),E(a=1)),("limiter on -> off",E(a=1),E()),("detector RMS -> Peak",E(),E(mode=1)),("detector Peak -> RMS",E(mode=1),E()),
 ("attack 10 -> 0.1 ms (coefficient, no ramp)",E(),E(att=0.1)),("release 120 -> 10 ms (coefficient, no ramp)",E(),E(rel=10))]
print(f"{'event':44} | ref kappa | smoothed x | snap x (hard control)")
for name,P0,P1 in events:
    y0,_=render(P0,P0); y1,_=render(P1,P1)
    ref=max(kappa(y0,0.9,1.4),kappa(y1,0.9,1.4))
    ys,_=render(P0,P1); yh,_=render(P0,P1,snap=True)
    print(f"{name:44} | {ref:.2e} | {kappa(ys,0.9,1.4)/ref:8.2f} | {kappa(yh,0.9,1.4)/ref:8.1f}")
