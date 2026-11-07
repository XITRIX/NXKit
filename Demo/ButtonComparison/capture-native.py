"""Build/run the finite public modern UIButton oracle; Simulator only."""
from pathlib import Path
import hashlib,json,plistlib,shutil,subprocess,sys,time
source=Path(__file__).resolve().parent;device=sys.argv[1];out=Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=True)
app=out/'NativeButtonReference.app';app.mkdir(exist_ok=True)
info=plistlib.loads((source.parent/'GlassComparison/Info.plist').read_bytes());info.update(CFBundleIdentifier='org.nxkit.NativeButtonReference',CFBundleName='Native Button Reference',CFBundleExecutable='NativeButtonReference');(app/'Info.plist').write_bytes(plistlib.dumps(info));shutil.copy2(source/'NativeButtonReference.m',out/'NativeButtonReference.m')
sdk=Path(subprocess.check_output(['xcrun','--sdk','iphonesimulator','--show-sdk-path'],text=True).strip());subprocess.run(['xcrun','--sdk','iphonesimulator','clang','-target','arm64-apple-ios26.0-simulator','-isysroot',str(sdk),'-fobjc-arc','-framework','UIKit','-framework','QuartzCore','-framework','Foundation',str(out/'NativeButtonReference.m'),'-o',str(app/'NativeButtonReference')],check=True);subprocess.run(['codesign','--force','--sign','-',str(app)],check=True);subprocess.run(['xcrun','simctl','install',device,str(app)],check=True)
container=Path(subprocess.check_output(['xcrun','simctl','get_app_container',device,info['CFBundleIdentifier'],'data'],text=True).strip());path=container/'Documents/button-reference.json';path.unlink(missing_ok=True);subprocess.run(['xcrun','simctl','launch','--terminate-running-process',device,info['CFBundleIdentifier']],check=True)
deadline=time.monotonic()+60
while not path.exists():
 if time.monotonic()>deadline:raise TimeoutError('Native button trace did not complete')
 time.sleep(.1)
shutil.copy2(path,out/'button-reference.json');subprocess.run(['xcrun','simctl','terminate',device,info['CFBundleIdentifier']],check=True)
d=json.loads(path.read_text());headers={}
for name in ['UIButton.h','UIButtonConfiguration.h','UIBackgroundConfiguration.h']:
 p=sdk/'System/Library/Frameworks/UIKit.framework/Headers'/name;headers[name]=hashlib.sha256(p.read_bytes()).hexdigest()
manifest={'device':device,'sdk':str(sdk),'headersSHA256':headers,'sourceSHA256':hashlib.sha256((out/'NativeButtonReference.m').read_bytes()).hexdigest(),'traceSHA256':hashlib.sha256(path.read_bytes()).hexdigest(),'os':d['os'],'scale':d['scale'],'scope':d['scope'],'counts':{k:len(d[k])for k in ['defaults','matrix','corners','roles','actions','updates','custom','factory','dispatchMatrix']}};(out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print(json.dumps(manifest))
