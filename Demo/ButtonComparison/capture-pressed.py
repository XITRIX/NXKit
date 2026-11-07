"""Finite native OS-contact recordings; retain actual event and presentation timelines."""
from pathlib import Path
import gzip,hashlib,json,plistlib,runpy,shutil,subprocess,sys
source=Path(__file__).resolve().parent;device=sys.argv[1];out=Path(sys.argv[2]).resolve();case_source=Path(sys.argv[3]).resolve();out.mkdir(parents=True,exist_ok=True)
sys.argv=[str(source.parent/'GlassComparison/build-interaction.py'),str(out),str(case_source)];runpy.run_path(sys.argv[0],run_name='__main__')
for name in ['PressedReference.m','PressedUITests.m']:shutil.copyfile(source/name,out/name)
project=out/'Interaction.xcodeproj/project.pbxproj';s=project.read_text().replace(str(source.parent/'GlassComparison/InteractionReference.m'),str(out/'PressedReference.m')).replace(str(source.parent/'GlassComparison/InteractionUITests.m'),str(out/'PressedUITests.m')).replace('org.nxkit.GlassInteractionReference','org.nxkit.ButtonPressedReference').replace('org.nxkit.GlassInteractionUITests','org.nxkit.ButtonPressedUITests');project.write_text(s)
info=plistlib.loads((out/'Info.plist').read_bytes());info['CADisableMinimumFrameDurationOnPhone']=True;(out/'Info.plist').write_bytes(plistlib.dumps(info));cases=json.loads(case_source.read_text());log=out/'xcodebuild.log'
with log.open('w')as stream:result=subprocess.run(['xcodebuild','-project',str(out/'Interaction.xcodeproj'),'-scheme','Interaction','-destination','platform=iOS Simulator,id='+device,'-derivedDataPath',str(out/'build'),'-parallel-testing-enabled','NO','test'],stdout=stream,stderr=subprocess.STDOUT)
container=Path(subprocess.check_output(['xcrun','simctl','get_app_container',device,'org.nxkit.ButtonPressedReference','data'],text=True).strip());retained=[]
for c in cases:
 p=container/'Documents'/(c['id']+'.json')
 if not p.exists():continue
 raw=p.read_bytes();(out/(c['id']+'.json.gz')).write_bytes(gzip.compress(raw,mtime=0));d=json.loads(raw);retained.append({'id':c['id'],'traceSHA256':hashlib.sha256(raw).hexdigest(),'frames':len(d['frames']),'events':len(d['events']),'staticMatrix':len(d['staticMatrix'])})
manifest={'device':device,'cases':cases,'sourceSHA256':{name:hashlib.sha256((out/name).read_bytes()).hexdigest()for name in ['PressedReference.m','PressedUITests.m']},'xcodebuildExit':result.returncode,'traces':retained};(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print(json.dumps(manifest));raise SystemExit(result.returncode)
