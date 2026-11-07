"""Finite native public OS-tap oracle for modern UIButton toggles and menus."""
from pathlib import Path
import hashlib,json,runpy,shutil,subprocess,sys
source=Path(__file__).resolve().parent;device=sys.argv[1];out=Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=True)
cases=out/'cases.json';cases.write_text('[{}]\n');sys.argv=[str(source.parent/'GlassComparison/build-interaction.py'),str(out),str(cases)];runpy.run_path(sys.argv[0],run_name='__main__')
for name in ['TouchReference.m','ButtonUITests.m']:shutil.copy2(source/name,out/name)
project=out/'Interaction.xcodeproj/project.pbxproj';s=project.read_text().replace(str(source.parent/'GlassComparison/InteractionReference.m'),str(out/'TouchReference.m')).replace(str(source.parent/'GlassComparison/InteractionUITests.m'),str(out/'ButtonUITests.m')).replace('org.nxkit.GlassInteractionReference','org.nxkit.ButtonTouchReference').replace('org.nxkit.GlassInteractionUITests','org.nxkit.ButtonUITests');project.write_text(s)
log=out/'xcodebuild.log'
with log.open('w')as stream:subprocess.run(['xcodebuild','-project',str(out/'Interaction.xcodeproj'),'-scheme','Interaction','-destination','platform=iOS Simulator,id='+device,'-derivedDataPath',str(out/'build'),'-parallel-testing-enabled','NO','test'],stdout=stream,stderr=subprocess.STDOUT,check=True)
container=Path(subprocess.check_output(['xcrun','simctl','get_app_container',device,'org.nxkit.ButtonTouchReference','data'],text=True).strip());shutil.copy2(container/'Documents/button-touch.json',out/'button-touch.json')
manifest={'device':device,'sourceSHA256':{n:hashlib.sha256((out/n).read_bytes()).hexdigest()for n in ['TouchReference.m','ButtonUITests.m']},'traceSHA256':hashlib.sha256((out/'button-touch.json').read_bytes()).hexdigest(),'events':len(json.loads((out/'button-touch.json').read_text())),'scope':'Eight real XCUITest taps across four modern configurations, then two menu selection taps. Public UIButton APIs only.'};(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print(json.dumps(manifest))
