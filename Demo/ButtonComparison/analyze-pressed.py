"""Summarize observed geometry ranges and event ordering without inferring private code."""
from pathlib import Path
import gzip,hashlib,json,math,sys

source=Path(sys.argv[1]);raw=source.read_bytes()
if source.suffix=='.gz':raw=gzip.decompress(raw)
data=json.loads(raw);rows=[]
for baseline in data['baseline']:
 name=baseline['id'];frames=[f for f in data['frames']if f['id']==name];events=[e for e in data['events']if e['id']==name];geometry={}
 for frame in frames:
  for layer in frame['layers']:
   key=layer['path'];entry=geometry.setdefault(key,{'class':layer['class'],'samples':0,'scaleX':[math.inf,-math.inf],'scaleY':[math.inf,-math.inf],'width':[math.inf,-math.inf],'height':[math.inf,-math.inf],'opacity':[math.inf,-math.inf],'positionX':[math.inf,-math.inf],'positionY':[math.inf,-math.inf]});entry['samples']+=1;p=layer['presentation'];t=p['transform'];values={'scaleX':math.sqrt(sum(t[i]**2 for i in [0,1,2])),'scaleY':math.sqrt(sum(t[i]**2 for i in [4,5,6])),'width':p['bounds'][2],'height':p['bounds'][3],'opacity':p['opacity'],'positionX':p['position'][0],'positionY':p['position'][1]}
   for field,value in values.items():entry[field]=[min(entry[field][0],value),max(entry[field][1],value)]
 changes=[];previous=None
 for frame in frames:
  state=frame['state'];signature=(state['highlighted'],state['selected'],state['enabled'],tuple(state['titleColor'])if isinstance(state['titleColor'],list)else str(state['titleColor']))
  if signature!=previous:changes.append({'t':frame['t'],'state':state});previous=signature
 down=next((e for e in events if e['kind']=='rawBefore'and e['phase']==0),None);terminal=next((e for e in events if e['kind']=='rawBefore'and e['phase']in [3,4]),None)
 rows.append({'id':name,'frames':len(frames),'durationMS':(terminal['sampleT']-down['sampleT'])*1000 if down and terminal else None,'actions':[{'kind':e['kind'],'offsetMS':(e['t']-down['t'])*1000 if down else None,'highlighted':e['highlighted'],'selected':e['selected'],'tracking':e['tracking']}for e in events if e['kind']not in ['rawBefore','rawAfter']],'stateChanges':[dict(c,offsetMS=(c['t']-down['t'])*1000 if down else None)for c in changes],'presentationGeometry':geometry,'flexClasses':sorted({x['class']for f in frames for x in f.get('flex',[])})})
result={'request':data['request'],'os':data['os'],'scale':data['scale'],'traceSHA256':hashlib.sha256(raw).hexdigest(),'scope':'Observed presentation-layer ranges and logged event ordering. Geometry ranges do not identify implementation technique or establish physical-device performance.','staticMatrixCases':len(data['staticMatrix']),'rows':rows}
output=Path(sys.argv[2]);output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({'output':str(output),'styles':len(rows),'frames':len(data['frames']),'staticMatrix':len(data['staticMatrix'])}))
