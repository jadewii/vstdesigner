# Super VST Designer 🎛️

A drag-and-drop visual synthesizer and effects plugin builder powered by JUCE. Design your plugin UI, wire controls to DSP effects in real-time, and export a compiled VST3/AU plugin — no code required.

---

## ✨ Features

### 🎨 Visual Plugin Designer
- Drag-and-drop canvas for placing knobs, sliders, toggles, and buttons
- Load custom background artwork (anime, abstract, anything)
- Load custom knob image sets from folder
- Palette system — save and recall color styles
- Preset menu control with Previous/Next/Favorite navigation
- Zoom from 50–200%

### 🔊 Live Audio Preview
- Built-in synth engine (Sine, Saw, Square, Triangle waveforms)
- Arpeggiator with multiple patterns
- Real-time DSP preview — move a knob and hear the effect change immediately
- Edit Mode / Live Mode toggle

### 🎚️ Full FX Suite (DSP Modules)
| Module | Parameters |
|---|---|
| **Valhalla Plate (Modulated)** | Decay, Damp, Mod, Pre-Delay, Size, Mix |
| **Analog Delay** | Time, Warmth/Tone, Feedback, Mix |
| **Digital Delay** | Time, Feedback, Mix |
| **Chorus / Ensemble** | Rate, Depth, Mix |
| **Ultra-Q Filter (2x OS)** | Cutoff, Resonance |
| **Pro Tape Saturation** | Drive, Mix |
| **Phaser** | Rate, Depth, Feedback, Centre Freq, Mix |
| **Tremolo** | Rate, Depth, Mix |

### 🤖 Smart Mapping
- **LOFIVERB ★** one-click template: instantly wires all your controls to DSP effects by label name
- **Professional Smart Maps**: Ultra-LoFi, Chaos Mode, Cloud Ambient presets
- Properties panel for manual DSP module + param assignment

### 📦 Plugin Export
- Export canvas as a working JUCE VST3/AU plugin project
- Auto-generates `PluginProcessor.cpp`, parameter names, and LookAndFeel
- Build directly from the designer

---

## 🏗️ Architecture

```
VSTDesigner/
├── Source/
│   ├── MainComponent.cpp/h     # Core app, DSP engine, audio preview
│   ├── CanvasComponent.cpp/h   # Drag-and-drop UI canvas
│   ├── DraggableControl.cpp/h  # Individual control widgets
│   ├── PropertiesPanel.cpp/h   # Control properties + DSP routing panel
│   ├── ToolboxComponent.cpp/h  # Left toolbar (templates, controls, audio)
│   ├── ProjectData.h           # Data model (controls, canvas, DSP mappings)
│   ├── CodeExporter.cpp/h      # VST3 plugin code generator
│   └── ...
└── CMakeLists.txt
```

### DSP Signal Chain (Audio Preview)
```
Synth → Tape Saturation → Chorus → Phaser → Filter → Digital Delay → Analog Delay → Reverb → Tremolo → Compressor → Out
```

---

## 🚀 Building

```zsh
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(sysctl -n hw.ncpu)
open "VSTDesigner_artefacts/Release/Super VST Designer.app"
```

**Requirements:** Xcode + JUCE 8.x (via CMake FetchContent)

---

## 🎛️ LOFIVERB Template

The **LOFIVERB ★** button in the toolbox applies intelligent DSP wiring to your existing controls without moving or resizing anything. It matches controls by label and assigns:

| Label | → DSP Effect |
|---|---|
| Time | Analog Delay – time |
| Tone | Analog Delay – warmth |
| Feedback | Analog Delay – feedback |
| Mix | Analog Delay – mix |
| Predelay | Reverb – pre-delay |
| Size | Reverb – size |
| Decay / Infinite | Reverb – decay |
| Damping | Reverb – damping |
| Shimmer | Chorus – depth |
| Dark | Filter – cutoff |
| Bright | Filter – resonance |
| Degrade | Tape – drive |
| Freeze | Reverb – modulation |

---

## 📋 Roadmap

See [`vstd_modular_roadmap.md`](vstd_modular_roadmap.md) for the full vision: node-based DSP graph, pre-compiled DSP block library, instant plugin stitching.

---

*Built with JUCE · Designed for musicians who think visually*
