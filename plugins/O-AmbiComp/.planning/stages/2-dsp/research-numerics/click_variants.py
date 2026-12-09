"""Variants of click.py: slope-smoothed ratio, in-knee level, fast ballistics. Run from this directory."""
import numpy as np
src = open('click.py').read()
src = src.replace("R=ramp(P0['R'],P1['R'],ms(20))",
                  "R=1/(1-np.minimum(ramp(1-1/P0['R'],1-1/P1['R'],ms(20)),0.999999))")
src = src[:src.index("events=[")]
src += '''
def row(name,P0,P1,amp=1.0,f0=220.0):
    y0,_=render(P0,P0,amp=amp,f0=f0); y1,_=render(P1,P1,amp=amp,f0=f0)
    ref=max(kappa(y0,0.9,1.4),kappa(y1,0.9,1.4))
    ys,_=render(P0,P1,amp=amp,f0=f0); yh,_=render(P0,P1,snap=True,amp=amp,f0=f0)
    print(f"{name:52} | {ref:.2e} | {kappa(ys,0.9,1.4)/ref:8.2f} | {kappa(yh,0.9,1.4)/ref:8.1f}")
print("slope-smoothed ratio (s = 1 - 1/R linear 20 ms):")
row("ratio 3 -> 20",E(),E(R=20)); row("ratio 20 -> 1",E(R=20),E(R=1)); row("ratio 1 -> 20",E(R=1),E(R=20))
print("in-knee level (tone RMS at T):")
a=10**(-18/20)*np.sqrt(2)
row("knee 6 -> 20, level at T",E(),E(k=20),amp=a); row("knee 20 -> 0, level at T",E(k=20),E(k=0),amp=a); row("knee 0 -> 20, level at T, R 20",E(k=0,R=20),E(k=20,R=20),amp=a)
print("fast ballistics (attack 0.1 ms, release 10 ms), 1 kHz tone:")
row("detector RMS -> Peak",E(att=.1,rel=10),E(att=.1,rel=10,mode=1),f0=1000.0); row("detector Peak -> RMS",E(att=.1,rel=10,mode=1),E(att=.1,rel=10),f0=1000.0)
'''
exec(src)
