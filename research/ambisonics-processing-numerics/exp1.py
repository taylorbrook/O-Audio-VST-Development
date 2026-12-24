import sys; sys.path.insert(0,'.')
from sh import *
fs=48000; T=4800; t=np.arange(T)/fs; f0=1000  # 1 kHz, 100 cycles exact
sig=np.sin(2*np.pi*f0*t)
def harm(x,k):  # complex amplitude of k-th harmonic, per channel
    X=np.fft.rfft(x,axis=-1)/(T/2); return X[...,k*100]
def foa_dir(c):  # c: complex amps ACN SN3D [W,Y,Z,X]; use real part projection onto W phase
    ph=np.conj(c[0])/abs(c[0]); r=np.real(c*ph)
    W,Y,Z,X=r; return np.degrees(np.arctan2(Y,X)), np.sqrt(X*X+Y*Y+Z*Z)/W
print("== FOA per-channel tanh, SN3D. columns: drive, az_fund, |rV|fund, az_3rd, |rV|3rd, H3/H1(W) dB")
for azdeg in [90,30,45]:
    y=sh_n3d(1,np.radians(azdeg),0)[0]*n3d_to_sn3d(1)
    print("source az",azdeg, "SN3D gains",np.round(y,3))
    for d in [0.1,0.5,1,2,4,8]:
        x=np.tanh(d*np.outer(y,sig))/d
        c1=harm(x,1); c3=harm(x,3)
        a1,r1=foa_dir(c1); a3,r3=foa_dir(c3)
        print(f"  {d:4} {a1:7.2f} {r1:6.3f} {a3:7.2f} {r3:6.3f} {20*np.log10(abs(c3[0])/abs(c1[0])+1e-30):7.1f}")
# FuMa normalisation: W scaled 1/sqrt2 -> az 90 no longer invariant
print("FuMa (W*0.707) at az 90:")
y=sh_n3d(1,np.radians(90),0)[0]*n3d_to_sn3d(1); y[0]/=np.sqrt(2)
for d in [0.5,2,8]:
    x=np.tanh(d*np.outer(y,sig))/d; x[0]*=np.sqrt(2)
    c1=harm(x,1); c3=harm(x,3); print(" ",d, foa_dir(c1), foa_dir(c3))
