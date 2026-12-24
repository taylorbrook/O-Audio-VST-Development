import sys; sys.path.insert(0,'.')
from sh import *
from scipy.special import eval_legendre
fs=48000; T=4800; t=np.arange(T)/fs
sig=np.sin(2*np.pi*1000*t)
def harm(x,k):
    X=np.fft.rfft(x,axis=-1)/(T/2); return X[...,k*100]
tdaz,tdel=tdesign240()
U=np.stack([np.cos(tdel)*np.cos(tdaz),np.cos(tdel)*np.sin(tdaz),np.sin(tdel)],1)
def maxre(N):
    x=np.cos(np.radians(137.9/(N+1.51)))
    return np.array([eval_legendre(n,x) for n in range(N+1) for m in range(-n,n+1)])
def rE(c,N):
    """c complex N3D SH amps of one harmonic. decode w/ max-rE to 240pts, energy vector"""
    Y=sh_n3d(N,tdaz,tdel); g=Y@(maxre(N)*c)
    e=np.abs(g)**2; v=(e[:,None]*U).sum(0)/e.sum()
    return v
def angerr(v,az,el):
    u=np.array([np.cos(el)*np.cos(az),np.cos(el)*np.sin(az),np.sin(el)])
    return np.degrees(np.arccos(np.clip(v@u/np.linalg.norm(v),-1,1))), np.linalg.norm(v)
sn=lambda N: n3d_to_sn3d(N)
print("== Per-channel tanh on SN3D, order N. rE err(deg)/|rE| for fund and 3rd harm; ref |rE| clean")
rng=np.random.default_rng(1)
dirs=[(90,0),(30,0),(30,20),(137,-41)]
for N in [1,3,5,7]:
    ref=np.linalg.norm(rE(sh_n3d(N,0,0)[0],N))
    print(f"N={N} clean |rE|={ref:.3f}")
    for az,el in dirs:
        y=sh_n3d(N,np.radians(az),np.radians(el))[0]*sn(N)
        row=[]
        for d in [0.5,2,8]:
            x=np.tanh(d*np.outer(y,sig))/d
            c1=harm(x,1)/sn(N); c3=harm(x,3)/sn(N)
            e1=angerr(rE(c1,N),np.radians(az),np.radians(el)); e3=angerr(rE(c3,N),np.radians(az),np.radians(el))
            row.append(f"d{d}: f {e1[0]:5.1f}/{e1[1]:.2f} h3 {e3[0]:5.1f}/{e3[1]:.2f}")
        print(f"  ({az},{el}) "+" | ".join(row))
