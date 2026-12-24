import sys; sys.path.insert(0,'.')
from sh import *
src=open('exp3.py').read().split('fd=np.fibonacci')[0]
exec(src.split("exec(")[0]+src.split("else '')")[1])
def bin_(x,f): X=np.fft.rfft(x,axis=-1)/(T/2); return X[...,int(round(f/10))]
def vs_ls(x,N,f,K):
    az,el=fib(K); Y=sh_n3d(N,az,el); Q=(N+1)**2
    return np.linalg.pinv(Y)@f((Y@x)/Q)*Q
def dirstr(c,N):
    v=rEvec(c,N); az=np.degrees(np.arctan2(v[1],v[0])); el=np.degrees(np.arcsin(v[2]/np.linalg.norm(v)))
    return f"({az:6.1f},{el:5.1f})|{np.linalg.norm(v):.2f}"
A=(30,0,1000); B=(-100,10,1300)
comps={'fundA':1000,'fundB':1300,'h3A':3000,'h3B':3900,'2A-B':700,'2B-A':1600,'2A+B':3300}
for N in [1,3]:
    Q=(N+1)**2; sn=n3d_to_sn3d(N)
    yA=sh_n3d(N,*np.radians(A[:2]))[0]; yB=sh_n3d(N,*np.radians(B[:2]))[0]
    sA=np.sin(2*np.pi*A[2]*t); sB=np.sin(2*np.pi*B[2]*t)
    x=np.outer(yA,sA)+np.outer(yB,sB)  # N3D
    d=2; f=lambda p: np.tanh(d*p)/d
    out={}
    out['perchanSN3D']=f(x*sn[:,None])/sn[:,None]
    out['virtSpk900']=vs_ls(x,N,f,900 if N==3 else 400)
    r=np.sqrt(np.sum(x**2,0))/(N+1); out['vecNorm']=x*(f(r)/np.maximum(r,1e-12))
    W=x[0]; out['Wdriven']=x*(f(np.abs(W))/np.maximum(np.abs(W),1e-12))
    out['separate']=np.outer(yA,f(sA))+np.outer(yB,f(sB))
    print(f"=== N={N}: A {A[:2]} {A[2]}Hz, B {B[:2]} {B[2]}Hz, tanh drive {d}. cells: rE dir (az,el)|rE|, level dB re fundA")
    print("method        "+"".join(f"{k:>24}" for k in comps))
    for m,o in out.items():
        ref=np.linalg.norm(bin_(o,1000))
        cells=[]
        for k,fr in comps.items():
            c=bin_(o,fr); lv=20*np.log10(np.linalg.norm(c)/ref+1e-12)
            cells.append(f"{dirstr(c,N)} {lv:5.0f}" if lv>-90 else " "*18+"  -inf")
        print(f"{m:13}"+"".join(f"{c:>24}" for c in cells))
