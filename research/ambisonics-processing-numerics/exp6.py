import sys; sys.path.insert(0,'.')
from sh import *
rng=np.random.default_rng(7)
fs=48000; T=48000*2
tdaz,tdel=tdesign240()
print("== Diffuse-ish field: M incoherent white-noise plane waves at random dirs. crest factors (dB) and peak ratios")
print("N  M | crest W | crest max-ch | crest sqrt(e) | max_k|p_k| / max_i|x_i,SN3D| | max_k|p_k|/max sqrt(e) | max|W|/max sqrt(e)")
for N in [1,3,5,7]:
    Q=(N+1)**2; sn=n3d_to_sn3d(N); Yg=sh_n3d(N,tdaz,tdel)
    for M in [1,2,8,64]:
        az=rng.uniform(-np.pi,np.pi,M); el=np.arcsin(rng.uniform(-1,1,M))
        S=rng.standard_normal((M,T))
        x=sh_n3d(N,az,el).T@S       # N3D (Q,T)
        e=np.sum(x**2,0)/Q; r=np.sqrt(e)
        p=(Yg@x)/Q                  # basic beams, peak-normalised
        xs=x*sn[:,None]
        cf=lambda v: 20*np.log10(np.max(np.abs(v))/np.sqrt(np.mean(v**2)))
        print(f"{N}  {M:2} | {cf(x[0]):5.1f} | {cf(np.max(np.abs(xs),0)):5.1f} | {cf(r):5.1f} | {20*np.log10(np.abs(p).max()/np.abs(xs).max()):6.2f} dB | {20*np.log10(np.abs(p).max()/r.max()):6.2f} dB | {20*np.log10(np.abs(x[0]).max()/r.max()):6.2f} dB")
# worst case: antiphase coherent pair -> beams exceed SH channel peaks?
print("== Coherent antiphase pair, separation sweep: max over 240 beams vs max SN3D channel (dB) vs sqrt(e)")
for N in [1,3]:
    Q=(N+1)**2; sn=n3d_to_sn3d(N); Yg=sh_n3d(N,tdaz,tdel)
    for sep in [30,60,90,180]:
        y=sh_n3d(N,0,0)[0]-sh_n3d(N,np.radians(sep),0)[0]
        p=np.abs(Yg@y/Q).max(); ch=np.abs(y*sn).max(); r=np.linalg.norm(y)/(N+1)
        print(f" N={N} sep={sep:3}: beamMax {20*np.log10(p):6.2f} chMax {20*np.log10(ch):6.2f} sqrt(e) {20*np.log10(r):6.2f}  W {20*np.log10(abs(y[0])+1e-12):7.2f}")
