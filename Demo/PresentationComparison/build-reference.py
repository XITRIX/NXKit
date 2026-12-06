"""Generate the native presentation reference and paired simulator UI tests."""
from pathlib import Path
import json
import plistlib
import subprocess
import sys

source = Path(__file__).resolve().parent
output = Path(sys.argv[1]).resolve()
output.mkdir(parents=True, exist_ok=True)
cases = output / "presentation-cases.json"
cases.write_text(json.dumps([{"id": "presentation-comparison"}]) + "\n")
generator = source.parent / "GlassComparison" / "build-interaction.py"
subprocess.run([sys.executable, generator, output, cases], check=True)

project = output / "Interaction.xcodeproj" / "project.pbxproj"
settings = project.read_text()
for original, replacement in {
    str(generator.parent / "InteractionReference.m"): str(source / "NativePresentationReference.m"),
    str(generator.parent / "InteractionUITests.m"): str(source / "PresentationReferenceUITests.m"),
    "org.nxkit.GlassInteractionReference": "org.nxkit.NativePresentationReference",
    "org.nxkit.GlassInteractionUITests": "org.nxkit.PresentationReferenceUITests",
}.items():
    settings = settings.replace(original, replacement)
project.write_text(settings)

plist = output / "Info.plist"
info = plistlib.loads(plist.read_bytes())
info.update(CFBundleName="Presentation Reference", CFBundleDisplayName="Presentation Reference",
            CADisableMinimumFrameDurationOnPhone=True)
plist.write_bytes(plistlib.dumps(info))
