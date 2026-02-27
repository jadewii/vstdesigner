#pragma once
#include "CanvasComponent.h"
#include "CodeExporter.h"
#include "PresetManager.h"
#include "ProjectData.h"
#include "PropertiesPanel.h"
#include "ReferenceSynth.h"
#include "SuperDSP.h"
#include "ToolboxComponent.h"
#include <JuceHeader.h>
#include <juce_dsp/juce_dsp.h>

class MainComponent : public juce::AudioAppComponent, public juce::KeyListener {
public:
  MainComponent();
  ~MainComponent() override;

  void paint(juce::Graphics &g) override;
  void resized() override;
  bool keyPressed(const juce::KeyPress &key,
                  juce::Component *originatingComponent) override;
  using juce::Component::keyPressed;

  // AudioAppComponent overrides
  void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
  void
  getNextAudioBlock(const juce::AudioSourceChannelInfo &bufferToFill) override;
  void releaseResources() override;

private:
  // Audio Playback
  ReferenceSynth referenceSynth;
  ProjectData projectData;

  ToolboxComponent toolbox;
  juce::Viewport toolboxViewport;
  CanvasComponent canvas;
  PropertiesPanel propertyPanel;
  juce::Viewport canvasViewport;

  ControlType pendingControlType = ControlType::Knob;
  bool placingControl = false;

  // Smart placement - track last placed control for building rows
  juce::Point<int> lastPlacedPosition{-1, -1};
  ControlType lastPlacedType = ControlType::Knob;
  int lastPlacedWidth = 80;

  // Current color palette - used for ALL new controls (knobs, sliders, buttons)
  juce::Colour palettePrimary = juce::Colour(0xff3a3a4a);   // Outer/background
  juce::Colour paletteSecondary = juce::Colour(0xff2a2a3a); // Inner/face
  juce::Colour paletteAccent = juce::Colour(0xff7ac0a0); // Indicator/highlight

  // Simple undo system - just store complete snapshots of all controls
  std::vector<std::vector<ControlData>> undoStack;

  void recordSnapshot();
  void undo();

  void loadBackgroundImage();
  void loadKnobFolder();
  void saveProject();
  void loadProject();
  void exportCode();
  void setZoom(int zoomPercent);
  void applyTemplate(const juce::String &templateName);
  void clearAllControls();
  void autoLoadKnobs();
  void autoLoadRandomBackground();
  void applySmartMapping(const juce::String &tag);

  // Template variation tracking
  std::map<juce::String, int> templateVariationIndex;

  int currentZoom = 100;
  int baseCanvasWidth = 800;
  int baseCanvasHeight = 600;

  // Clipboard for copy/paste
  std::unique_ptr<ControlData> clipboard;

  // Preset management
  std::unique_ptr<PresetManager> presetManager;
  void setupPresetCallbacks(DraggableControl *presetControl);

  void onCanvasClicked(juce::Point<int> position);
  void copySelectedControl();
  void pasteControl();
  void exportToPlugin();
  void buildAndTest();
  void sendToWorkbench();
  void loadDSPFiles();
  void buildPlugin();

  bool isPlayingSynth = false;
  double currentSampleRate = 44100.0;

  // Super Preview DSP Modules
  SuperReverb reverb;
  juce::dsp::Reverb::Parameters reverbParams;

  // Digital delay (clean repeat)
  juce::dsp::DelayLine<float> delayLine{192000};
  std::vector<float> delayFeedbackBufferL;
  std::vector<float> delayFeedbackBufferR;
  float delayMix = 0.0f;
  float delayFeedback = 0.3f;
  float delayTime = 0.25f;

  // Analog delay (warm, filtered repeats)
  juce::dsp::DelayLine<float> analogDelayLine{192000};
  juce::dsp::StateVariableTPTFilter<float> analogDelayLPF; // warmth/coloring
  float analogDelayMix = 0.0f;
  float analogDelayFeedback = 0.4f;
  float analogDelayTime = 0.3f;
  float analogDelayWarmth = 0.6f; // 0=bright, 1=dark
  std::vector<float> analogFbBufL;
  std::vector<float> analogFbBufR;

  float tapeDrive = 1.0f;
  SuperFilter filter;
  juce::dsp::Chorus<float> chorus;
  juce::dsp::WaveShaper<float> tapeSaturation{
      [](float x) { return std::tanh(x); }};
  juce::dsp::StateVariableTPTFilter<float> tapeLowpass;
  juce::dsp::Compressor<float> compressor;
  float reverbPreDelay = 0.0f;

  // Phaser
  juce::dsp::Phaser<float> phaser;

  // Tremolo (LFO-based amplitude modulation)
  float tremoloRate = 4.0f;  // Hz
  float tremoloDepth = 0.5f; // 0-1
  float tremoloMix = 0.0f;
  float tremoloPhase = 0.0f;

  juce::Label statusLabel;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
