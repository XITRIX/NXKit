"""Summarize observed ongoing-tracking containment; initial hit area stays separate."""
from pathlib import Path
import gzip,json,sys
p=Path(sys.argv[1]);data=json.loads(gzip.decompress(p.read_bytes())if p.suffix=='.gz'else p.read_bytes());contacts={}
for e in data['events']:
 if e['kind']!='rawAfter' or e['phase']!=1 or not e.get('localPoint'):continue
 contact=e['contactSequence'];x,y=e['localPoint'];_,_,w,h=e['buttonBounds'];outside=max(-x,x-w,-y,y-h,0);row=contacts.setdefault(contact,{'axis':['bottom','left','diagonal'][contact-1]if contact<=3 else'unknown','points':[]});row['points'].append({'point':[x,y],'outside':outside,'inside':e['touchInside'],'highlighted':e['highlighted'],'strictPointInside':e['strictPointInside']})
for row in contacts.values():
 inside=[r['outside']for r in row['points']if r['inside']];outside=[r['outside']for r in row['points']if not r['inside']];row['maxOutsideStillInside']=max(inside,default=None);row['minOutsideNoLongerInside']=min(outside,default=None)
result={'request':data['request'],'contacts':contacts};out=Path(sys.argv[2]);out.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:{x:y for x,y in v.items()if x!='points'}for k,v in contacts.items()}))
