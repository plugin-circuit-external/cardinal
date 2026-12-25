# Cardinal as a WCLAP

Cardinal 26.02 (tag `26.02`, 8aa0fc7), variant **Synth**: no audio inputs, stereo out, MIDI in and out. Rack's own editor, drawn with
NanoVG on WebGL. Build with [circuit-forge](https://github.com/plugin-circuit-external/circuit-forge):

```
wclap/fetch-deps.sh     # jansson, zstd, libsamplerate, in the versions Rack uses
git submodule update --init --depth 1 dpf src/Rack plugins/Fundamental plugins/HetrickCV plugins/nonlinearcircuits
                        # and inside them: dpf/dgl/src/pugl-upstream, src/Rack/dep/*, plugins/HetrickCV/Gamma
scripts/build-port.sh ../cardinal
```

## How it works

The rack exists twice. The module's makes the sound and has no widgets, the page's has the widgets and never processes. Both use Rack's
engine and patch code, and `common/RackSync.hpp` sends the differences: modules, cables, parameters, module data and files to the
module; moved parameters, lights, port voltages, meters and scopes to the page. Modules whose widget reads members of the module
directly need a few lines in `common/modules/`; those that only show parameters and lights need nothing.

The module has its files (manifests, start patch) in memory, the page has the artwork.

## Modules in the build (133)

- **Cardinal**: Blank, Host Audio 2 and 8, Host CV, Host MIDI, MIDI CC, MIDI Gate, MIDI Map, Host Parameters, Parameters Map, Host Time,
  Text Editor
- **Fundamental** (GPL-3.0): all 26 that Cardinal has
- **HetrickCV** (CC0): all 76
- **Nonlinear Circuits** (CC0): all 19

A start patch (VCO, ADSR, VCA) replaces upstream's, which needs modules that aren't here. Host parameters 1 to 14 are mapped to it.

## Not in the build

- Cardinal's Carla, Ildaeil, MPV (need other programs), Audio File, Audio to CV Pitch, AIDA-X, glBars, Sassy Scope, Expander MIDI (not
  tried).
- All other collections. A patch that uses one opens without it and without a warning, and loses it when saved.
- **May not be redistributed freely, never add as they are** (docs/LICENSES.md): the artwork of Animated Circuits, AS, Bidoo, dBiz, Grande,
  Impromptu, Lyrae, MindMeld, Orbits, Rebel Tech, unless, ZZC, Surge XT; Befaco's components; Audible Instruments, ESeries and
  Arable (permission for Cardinal only); Mog's components.
- Rack's Component Library (knobs, ports, screws) is CC BY-NC. `components.py` draws replacements, which are CC0. Knobs and ports therefore look
  different from Rack's. The Miku artwork (CC BY-NC) and HetrickCV's Effra font (commercial) are left out as well.

To add a collection: `collection()` in `CMakeLists.txt`, its name in `COLLECTIONS`, its models in `common/plugins.cpp`, the licence in
`CMakeLists.txt`, and code in `common/modules/` for every widget that reads its module.

## Tried and working

In headless Chromium, Firefox and WebKit: rendering, knobs, saving and reopening, high DPI, a lost WebGL context. In Chromium: cables, moving,
adding and deleting modules, search in the module browser, context menu, randomise, factory preset (Quantizer), zoom, resizing, import and
download of patches, own wavetables, text editor, dark and light mode, host automation, meters and scope. A patch with all modules but one loads,
runs, saves and comes back.

## What doesn't work

- View settings (dark mode, cable opacity, favourites) are lost when the page closes.
- No "Save", remote control or "Overwrite template". The host keeps the session, and patches can be downloaded.
- No CPU meter in the page. Host MIDI's "Panic" entry has no effect.
- A module that randomises something that is neither a parameter nor in its JSON data does it in the page only.
- The page takes nearly all keys while it has the focus: the host's shortcuts don't arrive.
- While a patch is replaced, a block that needs the engine is silent instead of waiting.
- No SysEx: MIDI events have three bytes at most.

Not tested: touch, real hosts and their windows, keyboard shortcuts, moving between screens, MIDI Map's learning, patches from Rack itself.

## Changes in Cardinal's own files

All behind `CARDINAL_WCLAP`, about 150 lines: `include/helpers.hpp`, `src/CardinalCommon.cpp`, `src/CardinalPlugin.cpp`,
`src/CardinalPluginContext.hpp`, `src/CardinalRemote.cpp`, `src/CardinalUI.cpp`, `src/override/Engine.cpp`, `src/override/MenuBar.cpp`,
`src/override/Window.cpp` (the smallest size follows the browser's zoom),
`plugins/Cardinal/src/TextEditor.cpp` (no additional empty line on each save). Without the define: `src/custom/dep.cpp` includes `<cstdlib>`.
