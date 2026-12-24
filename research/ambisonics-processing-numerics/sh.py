import numpy as np, re
from scipy.special import lpmv, factorial
def sh_n3d(N, az, el):
    """real SH, ACN, N3D, no Condon-Shortley. az, el arrays (rad). returns (len, (N+1)^2)"""
    az=np.atleast_1d(az); el=np.atleast_1d(el)
    out=np.zeros((az.size,(N+1)**2))
    s=np.sin(el)
    for n in range(N+1):
        for m in range(-n,n+1):
            am=abs(m)
            P=lpmv(am,n,s)*(-1)**am
            norm=np.sqrt((2*n+1)*(2-(m==0))*factorial(n-am)/factorial(n+am))
            trig=np.cos(m*az) if m>=0 else np.sin(am*az)
            out[:,n*n+n+m]=norm*P*trig
    return out
def n3d_to_sn3d(N):
    return np.array([1/np.sqrt(2*n+1) for n in range(N+1) for m in range(-n,n+1)])
def tdesign240():
    t=open(__import__('os').path.join(__import__('os').path.dirname(__file__),'tdesign240.h')).read()
    arr=[]
    for name in ['tDesignX','tDesignY','tDesignZ']:
        body=t.split(name+'[240] = {')[1].split('}')[0]
        arr.append(np.array([float(v.strip().rstrip('f')) for v in body.replace('\n',' ').split(',') if v.strip()]))
    x,y,z=arr
    return np.arctan2(y,x), np.arcsin(np.clip(z,-1,1))
def fib(K):
    i=np.arange(K)+0.5
    el=np.arcsin(1-2*i/K); az=np.pi*(1+5**0.5)*i
    return az, el
