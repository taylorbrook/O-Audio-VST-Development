import sys; sys.path.insert(0,'.')
from sh import *
from scipy.special import eval_legendre
exec(open('exp2.py').read().split('sn=lambda')[0].split('fs=48000')[1].join(['fs=48000','']) if False else '')
fs=48000; T=4800; t=np.arange(T)/fs; sig=np.sin(2*np.pi*1000*t)
def harm(x,k):
    X=np.fft.rfft(x,axis=-1)/(T/2); return X[...,k*100]
tdaz,tdel=tdesign240()
U=np.stack([np.cos(tdel)*np.cos(tdaz),np.cos(tdel)*np.sin(tdaz),np.sin(tdel)],1)
def maxre(N):
    x=np.cos(np.radians(137.9/(N+1.51)))
    return np.array([eval_legendre(n,x) for n in range(N+1) for m in range(-n,n+1)])
def rEvec(c,N):
    Y=sh_n3d(N,tdaz,tdel); g=Y@(maxre(N)*c); e=np.abs(g)**2
    return (e[:,None]*U).sum(0)/e.sum()
def angerr(v,az,el):
    u=np.array([np.cos(el)*np.cos(az),np.cos(el)*np.sin(az),np.sin(el)])
    return np.degrees(np.arccos(np.clip(v@u/np.linalg.norm(v),-1,1))), np.linalg.norm(v)
def vs_sat(x,N,f,grid):  # x: N3D (Q,T); basic decode to grid, f, re-encode
    az,el=grid; Y=sh_n3d(N,az,el); K=len(az); Q=(N+1)**2
    p=(Y@x)/Q            # beam peak-normalised: plane wave amplitude s at look dir
    return Y.T@f(p)*Q/K
fd=np.fibonacci if False else None
print("== Virtual-speaker (240-pt t-design, basic beams) tanh. rE err/|rE| fund, h3; h3 energy retained vs dense-grid continuum")
rng=np.random.default_rng(3)
dense=fib(20000)
for N in [1,3,5,7]:
    Q=(N+1)**2
    for d in [0.5,2,8]:
        f=lambda p: np.tanh(d*p)/d
        errs=[];re1=[];re3=[];ret=[];pord=[]
        for i in range(12):
            az=rng.uniform(-np.pi,np.pi); el=np.arcsin(rng.uniform(-1,1))
            x=np.outer(sh_n3d(N,az,el)[0],sig)
            out=vs_sat(x,N,f,(tdaz,tdel))
            c1=harm(out,1); c3=harm(out,3)
            e1=angerr(rEvec(c1,N),az,el); e3=angerr(rEvec(c3,N),az,el)
            errs.append(max(e1[0],e3[0])); re1.append(e1[1]); re3.append(e3[1])
            # continuum: h3 energy over sphere of f(beam) vs energy of truncated SH
            Yd=sh_n3d(N,*dense); pdn=f((Yd@x)/Q); h3full=np.mean(np.abs(harm(pdn,3))**2)
            h3trunc=np.sum(np.abs(harm(out,3))**2)/Q**2  # mean over sphere of |Y^T c|^2 = ||c||^2 (N3D) -> scaled
            ret.append(h3trunc/h3full)
            # per-order energy of fund (rotation invariant check)
            pord.append([np.sum(np.abs(c1[n*n:(n+1)**2])**2) for n in range(N+1)])
        pord=np.array(pord); spread=np.max(pord.std(0)/pord.mean(0))
        print(f"N={N} d={d}: maxDirErr {max(errs):5.2f}deg |rE|f {np.mean(re1):.3f} |rE|h3 {np.mean(re3):.3f} h3 kept {np.mean(ret)*100:5.1f}% ; per-order fund energy rel.std {spread*100:.2f}%")
