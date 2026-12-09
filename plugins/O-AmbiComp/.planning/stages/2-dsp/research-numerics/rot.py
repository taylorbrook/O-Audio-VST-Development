import numpy as np
from collections import deque
f32=np.float32; fs=48000
rng=np.random.default_rng(11)
def order_of(Q): return np.array([n for n in range(int(np.sqrt(Q))) for _ in range(2*n+1)])
def blockorth(N):
    Q=(N+1)**2; M=np.zeros((Q,Q)); o=0
    for n in range(N+1):
        k=2*n+1; q,_=np.linalg.qr(rng.standard_normal((k,k))); M[o:o+k,o:o+k]=q; o+=k
    return M
def T_op(x,N,T=-18.0,R=3.0,k=6.0,att=10.0,rel=120.0,ceil_db=-1.0,limiter=True,L=144,Lmax=240,D=12):
    Q,n=x.shape; od=order_of(Q)
    Pn=np.stack([(x[od==m]**2).sum(0,dtype=f32) for m in range(N+1)])
    w=np.array([2*m+1 for m in range(N+1)],dtype=f32)
    e=((w[:,None]*Pn).sum(0,dtype=f32)/f32(w.sum())).astype(f32)
    lv=np.sqrt(e,dtype=f32); LdB=np.maximum(f32(20)*np.log10(np.maximum(lv,f32(1e-30)),dtype=f32),f32(min(-60,T-k/2)))
    aa=f32(1-np.exp(-1/(att*1e-3*fs))); ar=f32(1-np.exp(-1/(rel*1e-3*fs)))
    env=f32(min(-60,T-k/2)); g=np.empty(n,f32)
    for i in range(n):
        l=LdB[i]; env=env+(l-env)*(aa if l>env else ar)
        xx=env-f32(T)
        gr = f32(0) if xx<-k/2 else (xx-xx/f32(R) if xx>k/2 else f32(1-1/R)*(xx+f32(k/2))**2/f32(2*k))
        g[i]=f32(10)**(-gr/f32(20))
    grc=-20*np.log10(g.min())
    xm=(x*g[None,:]).astype(f32)
    gl=np.ones(n,f32); grl=0
    if limiter:
        c=f32(10**(ceil_db/20))
        Pm=np.stack([(xm[od==m]**2).sum(0,dtype=f32) for m in range(N+1)]).max(0)
        pk=np.sqrt(Pm,dtype=f32); pk=np.maximum(pk,np.concatenate([[0],pk[:-1]]).astype(f32))
        req=np.minimum(f32(1),c/np.maximum(pk,f32(1e-9)))
        rho=np.exp(-1/(0.1*fs)); u=0.0; Le=L-D; dq=deque(); box=deque([1.0]*Le); s=float(Le); dl=deque([f32(1)]*(Lmax-L))
        for i in range(n):
            u=max(1.0-float(req[i]),rho*u); hv=f32(1-u)
            while dq and dq[-1][1]>=hv: dq.pop()
            dq.append((i,hv))
            while dq[0][0]<i-Le: dq.popleft()
            mn=float(dq[0][1]); s+=mn; s-=box.popleft(); box.append(mn)
            dl.append(f32(s/Le)); gl[i]=dl.popleft()
        grl=-20*np.log10(gl.min())
    xd=np.concatenate([np.zeros((Q,Lmax),f32),x],1)[:,:n]
    gd=np.concatenate([np.ones(Lmax,f32),g])[:n]
    G=(gd*gl).astype(f32)
    return (xd*G[None,:]).astype(f32),grc,grl
n=24000
for N in (1,3,7):
    Q=(N+1)**2; od=order_of(Q)
    burst=np.where((np.arange(n)//3000)%2==0,1.0,0.05)
    for name,scale in (("diffuse",1.0),("hot +12 dB",4.0)):
        xd_=(rng.standard_normal((Q,n))/np.sqrt(2*od+1)[:,None]*burst*0.5*scale)
        x=xd_.astype(f32); worst=0
        y,grc,grl=T_op(x,N)
        for r in range(5):
            M=blockorth(N)
            xr=(M@x.astype(np.float64)).astype(f32)
            yr,_,_=T_op(xr,N)
            ref=M@y.astype(np.float64)
            worst=max(worst,np.linalg.norm(yr-ref)/np.linalg.norm(y))
        print(f"N={N} {name:11}: comp GR {grc:5.1f} dB, lim GR {grl:5.1f} dB, G-ROT rel Frobenius worst of 5 = {worst:.2e}")
