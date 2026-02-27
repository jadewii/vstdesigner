#pragma once
#include "ProjectData.h"
#include <JuceHeader.h>

class ToolboxComponent : public juce::Component {
public:
  ToolboxComponent();
  ~ToolboxComponent() override = default;

  void paint(juce::Graphics &g) override;
  void resized() override;
  void paintOverChildren(juce::Graphics &g) override;

  std::function<void(ControlType)> onControlSelected;
  std::function<void()> onLoadBackground;
  std::function<void()> onLoadKnobFolder;
  std::function<void(int)> onZoomChanged; // 50, 75, 100
  std::function<void()> onSaveProject;
  std::function<void()> onLoadProject;
  std::function<void()> onDesignPresetMenu;
  std::function<void(const juce::String &)> onApplyTemplate; // Template name
  std::function<void(const juce::String &)> onSmartMap;      // Mapping tag
  std::function<void()> onAlignRow;
  std::function<void()> onCenterControl;
  std::function<void(bool)> onMoveRowModeChanged;
  std::function<void()> onUndo;
  std::function<void()> onRedo;
  std::function<void(juce::Colour, juce::Colour, juce::Colour)>
      onPaletteSelected;
  std::function<void()> onExportToPlugin; // Export UI to plugin project
  std::function<void()> onLoadDSP;        // Load custom DSP files from AI
  std::function<void()> onBuildPlugin;    // Export + cmake build + install
  std::function<void()> onQuickRebuild;   // Re-run cmake --build only (fast)
  std::function<void()> onPlayAudio;
  std::function<void()> onStopAudio;
  std::function<void(int)> onSynthWaveformChanged;
  std::function<void(bool)> onArpToggled;
  std::function<void(bool)> onLiveModeToggled;

private:
  juce::Label titleLabel;
  juce::TextButton knobBtn, hSliderBtn, vSliderBtn;
  juce::TextButton toggleBtn, textBtn, labelBtn;
  juce::TextButton loadBgBtn, loadKnobFolderBtn;
  juce::TextButton undoBtn, redoBtn;
  juce::TextButton saveBtn, loadBtn, exportToPluginBtn;
  juce::TextButton loadDSPBtn;
  juce::Label dspStatusLabel;
  juce::TextButton editModeBtn, previewModeBtn;
  juce::TextButton buildPluginBtn;

  // Build progress bar (shown below Build & Install Plugin button)
  double buildProgress = -1.0; // -1 = hidden, 0..1 = active
  juce::ProgressBar buildProgressBar{buildProgress};
  juce::Label buildStatusLabel;
  bool buildInProgress = false;
  juce::TextButton quickRebuildBtn; // Skip export, just re-run cmake --build
  juce::TextButton presetMenuBtn;

  // Row preset buttons
  juce::Label rowsLabel;
  juce::TextButton row1Btn, row2Btn, row4Btn, row6Btn;
  juce::TextButton sliderRow1Btn, sliderRow2Btn;
  juce::TextButton clearBtn, randomBtn, lofiverbBtn;

  // Zoom selector
  juce::Label zoomLabel;
  juce::ComboBox zoomSelector;

  // Align row button
  juce::TextButton alignRowBtn;
  juce::TextButton centerBtn;

  // Move mode toggle
  juce::ToggleButton moveRowBtn;

  // Saved style slots
  juce::Label paletteLabel;
  juce::TextButton palette1Btn, palette2Btn, palette3Btn, palette4Btn;

public:
  // Saved palettes (outer, inner, indicator)
  juce::Colour savedPalette1[3] = {juce::Colour(0xff3a3a4a),
                                   juce::Colour(0xff2a2a3a),
                                   juce::Colour(0xff7ac0a0)};
  juce::Colour savedPalette2[3] = {juce::Colour(0xff2a2a2a),
                                   juce::Colour(0xff1a1a1a),
                                   juce::Colour(0xff606060)};
  juce::Colour savedPalette3[3] = {juce::Colour(0xff2a2a2a),
                                   juce::Colour(0xff1a1a1a),
                                   juce::Colour(0xff606060)};
  juce::Colour savedPalette4[3] = {juce::Colour(0xff2a2a2a),
                                   juce::Colour(0xff1a1a1a),
                                   juce::Colour(0xff606060)};
  int nextSaveSlot = 1;        // Which slot to save to next (1-4)
  int selectedPaletteSlot = 1; // Currently selected palette (1-4)

  void saveCurrentStyle(juce::Colour outer, juce::Colour inner,
                        juce::Colour indicator);
  void updateSelectedPalette(juce::Colour outer, juce::Colour inner,
                             juce::Colour indicator);
  void savePalettesToFile();
  void loadPalettesFromFile();
  void saveKnobStyleToCollection(const juce::String &name, juce::Colour outer,
                                 juce::Colour inner, juce::Colour indicator);
  void loadSavedKnobStyles();
  void saveKnobCollectionToFile();
  void loadKnobCollectionFromFile();

private:
  // Spacing control
  juce::Label spacingLabel;
  juce::Slider spacingSlider;

public:
  int getSpacing() const { return (int)spacingSlider.getValue(); }

  // Knob collection - grid view
  juce::Label knobCollectionLabel;
  juce::Viewport knobGridViewport;

  class KnobGridComponent : public juce::Component {
  public:
    ToolboxComponent &owner;
    static constexpr int knobsPerRow = 4;
    static constexpr int knobCellSize = 44;

    KnobGridComponent(ToolboxComponent &o) : owner(o) {}
    void paint(juce::Graphics &g) override;
    void mouseDown(const juce::MouseEvent &e) override;
    void updateSize();
  };
  std::unique_ptr<KnobGridComponent> knobGrid;

  juce::StringArray knobImagePaths;
  juce::Array<juce::Image> knobThumbnails;

public:
  // Called by MainComponent to update knob list
  void loadKnobsFromFolder(const juce::File &folder);
  void updateKnobList(const juce::StringArray &paths);

  // Get currently selected knob image path (empty if none)
  juce::String getSelectedKnobPath() const { return selectedKnobPath; }

public:
  // Update DSP status badge (called by MainComponent after loading DSP files)
  void setDSPStatus(bool loaded, const juce::String &filename = "");

  // Update the build progress bar (call on the message thread)
  // progress: -1 = hide, 0.0-1.0 = show with value
  void setBuildProgress(double progress, const juce::String &statusText);

private:
  juce::String selectedKnobPath; // Currently selected knob in the list
  bool dspLoaded = false;

  // Audio Transport Controls
  juce::TextButton playBtn, stopBtn;
  juce::ComboBox synthWaveSelector;
  juce::ToggleButton arpToggle;
  juce::Label audioSectionLabel;

  juce::Label smartMapLabel;
  juce::TextButton lofiBtn, chaoticBtn, ambientBtn;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ToolboxComponent)
};
