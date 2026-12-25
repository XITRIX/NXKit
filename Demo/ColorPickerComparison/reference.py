"""Build and launch the development-only UIKit reference on a booted iOS 27 simulator."""
import pathlib, platform, plistlib, subprocess, sys, time
run = subprocess.check_call
device = sys.argv[1] if len(sys.argv)>1 else 'booted'
bundle = 'org.nxkit.ColorPickerReference'
app = pathlib.Path('ColorPickerReference.app').resolve()
app.mkdir(exist_ok=True)
sdk = subprocess.check_output(['xcrun','--sdk','iphonesimulator','--show-sdk-path'],text=True).strip()
run(['xcrun','clang','-isysroot',sdk,'-target',platform.machine()+'-apple-ios27.0-simulator','-fobjc-arc',
     '-framework','QuartzCore','-framework','UIKit','-framework','Foundation',str(pathlib.Path(__file__).with_name('Reference.m')),'-o',str(app/'Reference')])
info = dict(CFBundleIdentifier=bundle,CFBundleExecutable='Reference',CFBundleName='Color Reference',
            CFBundlePackageType='APPL',CFBundleVersion='1',CFBundleShortVersionString='1.0',
            UILaunchScreen={},UIDeviceFamily=[1,2],MinimumOSVersion='27.0',
            UIApplicationSceneManifest={'UIApplicationSupportsMultipleScenes':False})
(app/'Info.plist').write_bytes(plistlib.dumps(info))
run(['codesign','--force','--sign','-',str(app)])
run(['xcrun','simctl','install',device,str(app)])
launch = ['xcrun','simctl','launch','--terminate-running-process',
           *([] if '--trace-sliders' in sys.argv else ['--stderr='+str(app.parent/'reference.log')]),device,bundle,*sys.argv[2:]]
# A reinstall of a running app can briefly race simulator launch services.
if subprocess.call(launch):
    time.sleep(1)
    run(launch)
