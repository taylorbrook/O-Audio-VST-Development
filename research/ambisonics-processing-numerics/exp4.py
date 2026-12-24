import sys; sys.path.insert(0,'.')
from sh import *
src=open('exp3.py').read().split('fd=np.fibonacci')[0]
exec(src.split("exec(")[0]+src.split("else '')")[1])
def vs_sat_ls(x,N,f,grid):
    az,el=grid; Y=sh_n3d(N,az,el); Q=(N+1)**2
    p=(Y@x)/Q; E=np.linalg.pinv(Y)
    return E@f(p)*Q
rng=np.random.default_rng(5)
for N,K in [(5,240),(5,900),(5,2500),(7,240),(7,900),(7,2500)]:
    grid=(tdaz,tdel) if K==240 else fib(K)
    d=8; f=lambda p: np.tanh(d*p)/d
    pord=[];h3=[]
    for i in range(16):
        az=rng.uniform(-np.pi,np.pi); el=np.arcsin(rng.uniform(-1,1))
        x=np.outer(sh_n3d(N,az,el)[0],sig)
        out=vs_sat(x,N,f,grid) if K==240 else vs_sat_ls(x,N,f,grid)
        c1=harm(out,1); c3=harm(out,3)
        pord.append([np.sum(np.abs(c1[n*n:(n+1)**2])**2) for n in range(N+1)])
        h3.append([np.sum(np.abs(c3[n*n:(n+1)**2])**2) for n in range(N+1)])
    pord=np.array(pord); h3=np.array(h3)
    print(f"N={N} K={K} d=8: per-order rel.std fund {np.max(pord.std(0)/pord.mean(0))*100:5.2f}%  h3 {np.max(h3.std(0)/h3.mean(0))*100:5.2f}%")
