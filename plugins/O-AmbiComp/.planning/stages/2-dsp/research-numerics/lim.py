import numpy as np
from collections import deque
from scipy.signal import resample_poly
f32=np.float32
fs=48000; D=12; Lmax=240
def design(D,beta=10.0):
    L=8*D+1; k=np.arange(L)-4*D
    return np.sinc(k/4.0)*np.kaiser(L,beta)
h=design(D)
ph=[h[r::4][:2*D] for r in (1,2,3)]   # ph[r-1][k] = h[4k+r], k=0..2D-1
print("== 1. table")
for r,p in enumerate(ph,1):
    pf=p.astype(f32)
    print(f"  phase {r}: taps {len(p)}, DC sum double {p.sum():.9f}, float32 {pf.astype(np.float64).sum():.9f}, sum|h| {np.abs(p).sum():.4f}, max |float-double| {np.abs(pf-p).max():.2e}")
print("  phase1 == reversed(phase3):", np.allclose(ph[0],ph[2][::-1]), " phase2 symmetric:", np.allclose(ph[1],ph[1][::-1]))
# float vs double table peak difference on noise
rng=np.random.default_rng(1)
x=rng.standard_normal(20000)
def interp(x,tabs):
    X=np.lib.stride_tricks.sliding_window_view(np.concatenate([np.zeros(2*D-1),x]),2*D)[:, ::-1]  # X[i,k]=x[i-k]
    return np.stack([np.concatenate([np.zeros(D),x])[:len(x)]]+[X@t for t in tabs],1)  # [i,p] time i-D+p/4
yd=interp(x,ph); yf=interp(x.astype(f32),[p.astype(f32) for p in ph])
print(f"  float32 path vs double path, white noise: max |diff| {np.abs(yd-yf).max():.2e} (rel to peak {np.abs(yd-yf).max()/np.abs(yd).max():.2e})")

print("== 2. release recursion returns to exactly 1.0f?")
rho=f32(np.exp(-1/(0.1*fs))); om=f32(1)-rho
hh=f32(0.05); u=f32(1)-f32(0.05); n1=n2=None
for n in range(int(fs*20)):
    hh=min(f32(1), rho*hh+om)
    u=rho*u
    if n1 is None and hh==f32(1): n1=n
    if n2 is None and f32(1)-u==f32(1): n2=n
print(f"  contract form h=rho*h+(1-rho): reaches 1.0f after {n1} samples (None = never in 20 s); final h = {float(hh):.9f}")
print(f"  deficit form u=rho*u, h=1-u : 1-u == 1.0f after {n2} samples = {n2/fs:.2f} s")

print("== 3. boxcar running sum (double) exact for float inputs >= 2^-20?")
for lo in (2.0**-20, 1e-9):
    Le=948; v=np.exp(rng.uniform(np.log(lo),0,2_000_00)).astype(f32).astype(np.float64)
    s=float(Le); buf=deque([1.0]*Le); worst=0.0
    for a in v:
        s+=a-0  ; s-=buf.popleft(); buf.append(a)
    exact=float(np.sum(np.array(buf)))  # fresh
    import math
    print(f"  inputs in [{lo:.1e},1]: running sum - math.fsum(window) after 2e5 steps = {s-math.fsum(buf):.3e}")

print("== 4. lookahead change during limiting: warm-up length")
class Chain:
    def __init__(s,L):
        s.L=L; s.Le=L-D; s.dq=deque(); s.i=0
        s.box=deque([1.0]*s.Le); s.sum=float(s.Le)
        s.dl=deque([1.0]*(Lmax-L)) if Lmax>L else None
    def step(s,hv):
        while s.dq and s.dq[-1][1]>=hv: s.dq.pop()
        s.dq.append((s.i,hv))
        while s.dq[0][0] < s.i-s.Le: s.dq.popleft()
        s.i+=1
        mn=s.dq[0][1]
        s.sum+=mn; s.sum-=s.box.popleft(); s.box.append(mn)
        g=s.sum/s.Le
        if s.dl is None: return g
        s.dl.append(g); return s.dl.popleft()
def run(x,c,Lseq,warm_fn,rel_ms=100.0,fade=480):
    # Lseq: list of (time, L). returns gain per sample
    T=len(x); y4=interp(x,ph); pkraw=np.abs(y4).max(1)
    rho=np.exp(-1/(rel_ms*1e-3*fs)); u=0.0; prev=0.0
    A=Chain(Lseq[0][1]); B=None; state=0; cnt=0; ev=1; g=np.ones(T); Lcur=Lseq[0][1]
    for i in range(T):
        pk=max(pkraw[i],prev); prev=pkraw[i]
        req=min(1.0,c/max(pk,1e-9))
        u=max(1-req,rho*u); hv=1-u
        ga=A.step(hv)
        if state==0 and ev<len(Lseq) and i>=Lseq[ev][0]:
            B=Chain(Lseq[ev][1]); state=1; cnt=warm_fn(Lseq[ev][1]); ev+=1
        if state==0: g[i]=ga
        else:
            gb=B.step(hv)
            if state==1:
                g[i]=ga; cnt-=1
                if cnt<=0: state=2; cnt=0
            else:
                w=(cnt+1)/fade; g[i]=(1-w)*ga+w*gb; cnt+=1
                if cnt>=fade: A=B; B=None; state=0
    return g
rng=np.random.default_rng(7); T=fs*2
env=np.where((np.arange(T)//2400)%2==0,8.0,0.3)     # 50 ms loud / 50 ms quiet, loud = +18 dB
x=rng.standard_normal(T)*env
c=10**(-1/20)
def check(g,label,t0=0):
    y=np.concatenate([np.zeros(Lmax),x])[:T]*g
    o4=np.abs(interp(y,ph))[t0:].max(); r16=np.abs(resample_poly(y,16,1,window=('kaiser',14.0)))[16*t0:].max()
    print(f"  {label}: output 4x peak {20*np.log10(o4):+.3f} dB, 16x ref {20*np.log10(r16):+.3f} dB (ceiling -1.000), max GR {-20*np.log10(g.min()):.1f} dB")
for L0 in (72,144,240):
    check(run(x,c,[(0,L0)],None),f"static L={L0}",1000)
sw=[(0,72)]+[(int(fs*(0.2+0.137*j)), (240,72,144,240,96)[j%5]) for j in range(12)]
check(run(x,c,sw,lambda L:Lmax),"12 switches, warm-up = Lmax (ARCHITECTURE)",1000)
check(run(x,c,sw,lambda L:Lmax+L-2*D),"12 switches, warm-up = Lmax + L - 2D",1000)
check(run(x,c,sw,lambda L:1),"12 switches, warm-up = 1 (control)",1000)
