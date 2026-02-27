# VSTDesigner: Modular DSP Factory Master Plan

## 1. The Vision
Instead of relying on AI to write unpredictable, hallucinatory C++ DSP code from scratch, VSTDesigner will transition into a **Node-Based DSP Factory**. 

We will curate a massive, rock-solid library of pre-written DSP blocks (Moog Ladder Filters, ChowTape Analog Degradation, Mutable Instruments Clouds Granular Synthesis, pristine Reverbs). 
Users will graphically map their UI controls directly to these blocks. `CodeExporter` will automatically stitch these perfectly-written blocks together to instantly compile a plugin.

## 2. Phase 1: Real-Time Audio Preview Environment
Before we can build a DSP graph, we need a way to hear it. Currently, VSTDesigner is silent.
- **Implement Audio I/O:** Add a `juce::AudioDeviceManager` to `MainComponent`.
- **Implement a Loop Player:** Add a mini-transport bar (Play/Stop/Load) to the Toolbox. It will load a user-selected `.wav` file (e.g., a drum loop or synth arp).
- **Create internal DSP Chain:** The playing loop will route through an internal `juce::AudioProcessorGraph` (or a monolithic Preview Processor) that mirrors the exact DSP blocks the user has added to their project.

## 3. Phase 2: The DSP Library Structure
We need to categorize and structure the high-end DSP blocks we will include in our factory. These will be pre-coded in a massive header `VSTDesignerDSPBlocks.h`.
- `[Analog Filter]` (Powered by `juce::dsp::LadderFilter`)
- `[Lofi Tape]` (Powered by ChowDSP open-source hysteresis models)
- `[Granular Engine]` (Powered by open-source Mutable Instruments Clouds code)
- `[Chorus / Ensemble]`
- `[Plate Reverb]`

## 4. Phase 3: Data Structure & UI Routing
The user must be able to visually route their knobs to these DSP blocks.
- **Update `ProjectData.h`:** Add `targetDSPModule: String` and `targetDSPParam: String` to the `ControlData` struct.
- **Update `PropertiesPanel.cpp`:** When a user selects a knob (e.g., "Flutter"), they no longer type a random parameter string. They will see two new ComboBox dropdowns:
    - **DSP Module:** (e.g., *Select "Lofi Tape"*)
    - **DSP Param:** (e.g., *Select "Wow Amount"*)

## 5. Phase 4: The Stitching Engine (`CodeExporter`)
Once the UI is hooked up to the internal graph, the final step is exporting the actual VST3.
- `exportToPlugin()` will no longer send a prompt to the Anthropic API to ask for C++ code.
- Instead, it will read `ProjectData`. If it sees "Lofi Tape", it grabs our pristine tape C++ template and injects it into `PluginProcessor.cpp`. Add the parameters, smooth them, and route them.
- **Instant Compilation:** Because we are just pasting known-good C++ code, the `cmake --build` step will be 100% predictable and take 5 seconds.

## 6. Phase 5: AI Hybrid Workflows (Future)
If a user wants a DSP effect that *isn't* in our master library, we open a dialog to "Generate Custom DSP Node". *Then* we call Claude 3.7 Sonnet, ask it to write a specific JUCE `Processor` class matching our block signature, and dynamically add it to the graph.
