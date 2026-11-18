import json,sys
r=json.load(open(sys.argv[1]))['rows']
for k in ('E-dyn-fps8','E-dyn-fps24'):
  x=r[k]; print(k, 'rAF', x.get('rafMedianMs'), x.get('rafP99Ms'), 'draw', x.get('drawMedianMs'), x.get('drawP99Ms'))
  for c,v in x.items():
    if isinstance(v,dict) and 'pass' in v:
      d=v.get('detail',{}); print('  ',v['pass'],c); 
      if isinstance(d,dict): print('     seen',d.get('bandsSeen'),'spans',d.get('liveSpanDb'),'moving',d.get('bandsMoving'))
      break
