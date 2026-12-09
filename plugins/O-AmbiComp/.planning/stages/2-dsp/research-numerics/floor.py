import numpy as np
fs=48000
def onset(floor_fn, att_ms, L, T=-18.0, R=3.0, k=6.0, pre=-200.0):
    # digital silence (level pre dB) for long, then constant level L dB. returns ms to 1 dB GR, ms to 90% final GR
    a=1-np.exp(-1/(att_ms*1e-3*fs))
    fl=floor_fn(T,k)
    env=max(pre,fl)
    def gr(env):
        x=env-T
        if x<-k/2: return 0.0
        if x>k/2: return x-x/R
        return (1-1/R)*(x+k/2)**2/(2*k)
    final=gr(L); t1=t90=None
    for n in range(int(fs*1.5)):
        lv=max(L,fl)
        env+=(lv-env)*(a if lv>env else a)
        g=gr(env)
        if t1 is None and g>=1.0: t1=(n+1)/fs*1e3
        if t90 is None and g>=0.9*final: t90=(n+1)/fs*1e3; break
    return t1,t90,final
laws={'-60 (O-Comp)':lambda T,k:-60.0,'-120 fixed':lambda T,k:-120.0,'min(-60,T-k/2)':lambda T,k:min(-60.0,T-k/2)}
for (T,k) in ((-18,6),(-40,6),(-60,20)):
  for L in (0,-12):
    if L<=T: continue
    print(f"T={T} k={k} R=3, step from silence to {L} dB")
    for att in (0.1,10,100):
        row=[]
        for name,f in laws.items():
            t1,t90,fin=onset(f,att,L,T,3.0,k)
            row.append(f"{name}: 1dB@{t1:7.2f} ms 90%@{t90:7.2f} ms")
        print(f"  att {att:5} ms | "+" | ".join(row)+f" | final GR {fin:.1f}")
# silence GR quirk
for name,f in laws.items():
    T,k,R=-60,20,20
    x=f(T,k)-T
    g=0 if x<-k/2 else (1-1/R)*(x+k/2)**2/(2*k)
    print(f"silence GR at T=-60 k=20 R=20, floor {name}: {g:.3f} dB")
