#pragma once
#include "DraggableControl.h"
#include "ProjectData.h"
#include <JuceHeader.h>

class PropertiesPanel : public juce::Component,
                        public juce::TextEditor::Listener,
                        public juce::Slider::Listener,
                        public juce::ComboBox::Listener,
                        public juce::ChangeListener {
public:
  PropertiesPanel();
  ~PropertiesPanel() override = default;

  void paint(juce::Graphics &g) override;
  void resized() override;

  void setSelectedControl(DraggableControl *ctrl);
  void setProjectData(ProjectData *project);

  void textEditorTextChanged(juce::TextEditor &) override;
  void sliderValueChanged(juce::Slider *) override;
  void comboBoxChanged(juce::ComboBox *) override;
  void changeListenerCallback(juce::ChangeBroadcaster *source) override;
  void showUnifiedColorPicker();
  void applyPickedColor(juce::Colour color);

  void showColourPicker();

  std::function<void()> onPropertyChanged;
  std::function<void()> onDeleteControl;
  std::function<void(juce::Colour, juce::Colour, juce::Colour)>
      onPaletteChanged;
  std::function<void(juce::Colour, juce::Colour, juce::Colour)> onSaveStyle;
  std::function<void(const juce::String &, juce::Colour, juce::Colour,
                     juce::Colour)>
      onSaveKnobToCollection;
  std::function<void(juce::Colour, juce::Colour, juce::Colour)>
      onCopyColorToNewControls; // Copy colors to palette for new controls
  std::function<void(int)> onStyleChangedForRow; // Apply style to all in row
  std::function<void(DraggableControl *, const juce::String &)>
      onControlChanged; // Record undo for any control change

private:
  DraggableControl *selectedControl = nullptr;
  ProjectData *projectData = nullptr;
  ControlData previousState; // State before any change (for undo tracking)
  bool trackingChanges = false;

  juce::Label titleLabel;
  juce::Label noSelectionLabel;

  // Control properties
  juce::Label idLabel, paramLabel, textLabel;
  juce::Label dspModuleLabel, dspParamLabel;
  juce::TextEditor idEditor, paramEditor, textEditor;
  juce::ComboBox dspModuleCombo, dspParamCombo;

  juce::Label xLabel, yLabel, wLabel, hLabel;
  juce::Slider xSlider, ySlider, wSlider, hSlider;

  juce::Label fontSizeLabel, fontLabel;
  juce::Slider fontSizeSlider;
  juce::ComboBox fontCombo;

  juce::Label textColourLabel;
  juce::TextButton textColourBtn;
  juce::Colour currentTextColour;

  // Knob color buttons (OFF state)
  juce::Label knobColoursLabel;
  juce::TextButton knobOuterBtn, knobInnerBtn, knobIndicatorBtn;
  int editingKnobColour =
      0; // 1=outer, 2=inner, 3=indicator, 4=onOuter, 5=onInner, 6=onIndicator

  // ON state color buttons (for buttons only)
  juce::Label onColoursLabel;
  juce::TextButton onOuterBtn, onInnerBtn, onIndicatorBtn;
  juce::ToggleButton previewOnBtn;

  juce::TextButton saveStyleBtn;
  juce::TextButton saveToCollectionBtn; // Save knob to collection
  juce::TextButton copyColorBtn;        // Copy colors to use on new controls
  juce::TextButton colorPickerBtn;      // Opens unified color picker

  // Style selectors
  juce::Label styleLabel;
  juce::ComboBox styleCombo;
  juce::Label trackStyleLabel;
  juce::ComboBox trackStyleCombo;
  juce::Label trackLengthLabel;
  juce::Slider trackLengthSlider; // 0-100% track length
  juce::Label orientationLabel;
  juce::ComboBox orientationCombo; // Vertical/Horizontal for sliders

  // Preset menu options
  juce::ToggleButton presetExpandedBtn;

  juce::TextButton deleteBtn;

  // Size adjustment buttons
  juce::Label sizeLabel;
  juce::TextButton sizeMinusBtn, sizePlusBtn;

  // Project properties
  juce::Label projectTitleLabel;
  juce::Label pluginNameLabel, companyLabel;
  juce::TextEditor pluginNameEditor, companyEditor;
  juce::Label canvasSizeLabel;
  juce::Slider canvasWSlider, canvasHSlider;

  void updateFromControl();
  void updateControlFromUI();
  void updateDspParamCombo(const juce::String &moduleName);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PropertiesPanel)
};
