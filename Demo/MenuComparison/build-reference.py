"""Generate the standalone UIKit reference and its simulator capture test."""

from pathlib import Path
import json
import plistlib
import subprocess
import sys

source = Path(__file__).resolve().parent
output = Path(sys.argv[1]).resolve()
output.mkdir(parents=True, exist_ok=True)
cases = output / "menu-cases.json"
cases.write_text(json.dumps([{"id": "menu-comparison"}]) + "\n")
generator = source.parent / "GlassComparison" / "build-interaction.py"
subprocess.run([sys.executable, generator, output, cases], check=True)

project = output / "Interaction.xcodeproj" / "project.pbxproj"
settings = project.read_text()
for original, replacement in {
    str(generator.parent / "InteractionReference.m"): str(source / "NativeMenuReference.m"),
    str(generator.parent / "InteractionUITests.m"): str(source / "MenuReferenceUITests.m"),
    "org.nxkit.GlassInteractionReference": "org.nxkit.NativeMenuReference",
    "org.nxkit.GlassInteractionUITests": "org.nxkit.MenuReferenceUITests",
}.items():
    settings = settings.replace(original, replacement)
project.write_text(settings)

plist = output / "Info.plist"
info = plistlib.loads(plist.read_bytes())
info["CFBundleName"] = "Menu Reference"
info["CFBundleDisplayName"] = "Menu Reference"
info["CADisableMinimumFrameDurationOnPhone"] = True
plist.write_bytes(plistlib.dumps(info))
