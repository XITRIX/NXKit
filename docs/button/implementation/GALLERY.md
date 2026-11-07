# Matched button appearance comparison

The retained [light](gallery-light.png) and [dark](gallery-dark.png) portable
galleries use the native fixture's 440×956 point canvas at true 3× density.
They contain twelve configuration factories and four authored states, with the
same frames, text, sizes and appearances as the
[native galleries](../native/README.md). The portable capture uses headless Skia
raster rendering with the app backend's Apple system font. The native capture
uses iOS 27.0 (24A434), compiled with the 27.1 SDK.

The comparison exposed and corrected two mistakes that public configuration
properties alone did not catch: a selected regular-glass fill was being washed
through its own material, and glass labels used the flat-style highlight color
rule. The regression suite now checks the composed selected fill and the
captured light/dark foreground rules, as well as the material properties.

[The measurement file](gallery-comparison.json) records each button's RGB error
and an interior background sample, together with image hashes. The eight flat
styles have a median mean absolute RGB error of 1.3819/255 and a maximum of
2.8849/255 across their 64 appearance/state combinations. The selected regular
glass in light mode samples native `[0,135,254]` versus portable `[0,136,255]`.
Dark selected regular glass retains an optical difference: native
`[20,165,255]` versus portable `[0,145,255]`. Other remaining differences include
edge antialiasing, shadows and the shared portable glass renderer's optical
approximation. These measurements describe this uniform-background fixture;
they are not a claim of pixel identity on arbitrary backdrops or during touch.

Reproduce from the repository root after building the raster harness:

```sh
/path/to/raster/ButtonTests --render /tmp/button-gallery
python3 docs/button/implementation/compare-gallery.py \
  docs/button/native /tmp/button-gallery /tmp/button-comparison.json
```

The script uses Python's standard library and `ffmpeg`, decodes without
resizing, and compares only the matched button rectangles. The operating
system's status bar is excluded. Physical deformation and animation are tested
separately from these authored `highlighted` state captures.
