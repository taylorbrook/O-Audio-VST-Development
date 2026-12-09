from fit import *
import sys
w=sys.argv[1]
if w=='diode':
    fit('diode',{'Vs':0.3,'G':1.0,'Is':2e-6})
    fit('diode',{'Vs':0.3,'G':1.0,'Is':2e-6},wthd=0.2)
    fit('diode',{'Vs':0.3,'G':1.0,'Is':2e-6},wthd=0.5,i100=0.5)
if w=='tube':
    fit('tube',{'Vs':3.0,'Go':0.02})
    fit('tube',{'Vs':3.0,'Go':0.02,'Rg':68e3})
    fit('tube',{'Vs':3.0,'Go':0.02,'Rg':68e3},i100=0.5)
