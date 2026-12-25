"""Run from the checkout with a booted light-mode simulator and ffmpeg."""
import json, pathlib, subprocess, sys, runpy, signal

source = pathlib.Path(__file__).resolve().parent
project_only = sys.argv[-1] == '--project-only'
device, variant, dest = sys.argv[1:-1] if project_only else sys.argv[1:]
out = pathlib.Path(dest).resolve()
out.mkdir(parents=True, exist_ok=True)
generator = source.parent / 'GlassComparison' / 'build-interaction.py'
cases = out / 'swipes.json'
cases.write_text('["swipe"]')
sys.argv = [str(generator), str(out), str(cases)]
runpy.run_path(str(generator), run_name='__main__')
reference = 'UpdateReference.m' if variant.startswith('Updates') else 'SwipeReference.m'
project = out / 'Interaction.xcodeproj'
pbx = project / 'project.pbxproj'
pbx.write_text(pbx.read_text().replace(str(generator.parent / 'InteractionReference.m'), str(source / reference))
               .replace(str(generator.parent / 'InteractionUITests.m'), str(source / 'SwipeUITests.m'))
               .replace('org.nxkit.GlassInteraction', 'org.nxkit.Updates' if variant.startswith('Updates') else 'org.nxkit.Swipe'))
if variant.startswith('Updates'):
    info = out / 'Info.plist'
    info.write_text(info.read_text().replace('Glass Interaction', 'Collection Updates'))
if project_only:
    sys.exit(0)
args = ['xcodebuild', '-project', str(project), '-scheme', 'Interaction',
        '-destination', 'platform=iOS Simulator,id=' + device, '-derivedDataPath', str(out / 'build'),
        '-parallel-testing-enabled', 'NO']
subprocess.run(args + ['build-for-testing'], check=True)
video = out / (variant + '.mp4')
recorder = subprocess.Popen(['xcrun', 'simctl', 'io', device, 'recordVideo', '--force', str(video)])
try:
    subprocess.run(args + ['test-without-building', '-only-testing:InteractionUITests/SwipeUITests/test' + variant], check=True)
finally:
    recorder.send_signal(signal.SIGINT)
    recorder.wait(timeout=30)

if variant == "History":
    root = subprocess.check_output(["xcrun", "simctl", "get_app_container", device,
                                    "ru.xitrix.remanga.nxkit", "data"], text=True).strip()
    fixture, = pathlib.Path(root).glob("**/capture-history-swipe/library.json")
    ids = [row["manga"]["id"] for row in json.loads(fixture.read_text())["history"]]
    if ids != ["3"]:
        raise RuntimeError(f"Expected only the untouched History entry, found {ids}")
