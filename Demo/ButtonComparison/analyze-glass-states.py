"""Decode retained CAFilter archives as plist data; never instantiate native objects."""
from pathlib import Path
import base64,gzip,hashlib,json,sys
source=Path(sys.argv[1]);output=Path(sys.argv[2]);raw=source.read_bytes()
if source.suffix=='.gz':raw=gzip.decompress(raw)
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'GlassComparison/SettingsProbe'))
from decode import unpack
data=json.loads(raw)
def filters(layer):
 for item in layer.get('value',{}).get('filters')or[]:yield item
 for child in layer.get('sublayers',[]):yield from filters(child)
rows=[]
for row in data['rows']:
 backgrounds=[f for f in filters(row['layerTree'])if f.get('type')=='glassBackground'];assert len(backgrounds)==1,(row['mode'],row['style'],row['state'])
 archive=base64.b64decode(backgrounds[0]['archiveBase64']);configuration=row['backgroundFields']['_configuration'];inputs=unpack(archive)['CAFilterInputs'];profile=hashlib.sha256(json.dumps(inputs,sort_keys=True,separators=(',',':')).encode()).hexdigest()
 rows.append({'mode':row['mode'],'style':row['style'],'state':row['state'],'material':configuration['_material'],'fill':configuration.get('backgroundColor'),'hasFill':configuration.get('hasBackgroundFill'),'filterArchiveSHA256':hashlib.sha256(archive).hexdigest(),'filterProfileSHA256':profile,'inputs':inputs})
result={'traceSHA256':hashlib.sha256(raw).hexdigest(),'os':data['os'],'scope':'Decoded existing filter archives and captured material dictionaries. No native filter setters or application execution.','rows':rows};output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({'rows':len(rows),'uniqueFilterProfiles':len({r['filterProfileSHA256']for r in rows}),'output':str(output)}))
