#include "PropertiesPanel.h"

PropertiesPanel::PropertiesPanel() {
  titleLabel.setText("PROPERTIES", juce::dontSendNotification);
  titleLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));
  titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff7ac0a0));
  titleLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(titleLabel);

  noSelectionLabel.setText("Select a control to edit",
                           juce::dontSendNotification);
  noSelectionLabel.setColour(juce::Label::textColourId,
                             juce::Colour(0xff808080));
  noSelectionLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(noSelectionLabel);

  auto setupLabel = [this](juce::Label &lbl, const juce::String &text) {
    lbl.setText(text, juce::dontSendNotification);
    lbl.setColour(juce::Label::textColourId, juce::Colour(0xffa0a0a0));
    lbl.setFont(juce::FontOptions(12.0f));
    addAndMakeVisible(lbl);
  };

  auto setupEditor = [this](juce::TextEditor &ed) {
    ed.setColour(juce::TextEditor::backgroundColourId,
                 juce::Colour(0xff2a3a3a));
    ed.setColour(juce::TextEditor::textColourId, juce::Colour(0xffe0e0e0));
    ed.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff4a5a5a));
    ed.addListener(this);
    addAndMakeVisible(ed);
  };

  auto setupSlider = [this](juce::Slider &s, double min, double max) {
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    s.setRange(min, max, 1.0);
    s.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff2a3a3a));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xff7ac0a0));
    s.setColour(juce::Slider::trackColourId, juce::Colour(0xff4a6a5a));
    s.addListener(this);
    addAndMakeVisible(s);
  };

  // Control properties
  setupLabel(idLabel, "ID:");
  setupLabel(paramLabel, "Parameter:");
  setupLabel(textLabel, "Label:");
  setupLabel(dspModuleLabel, "DSP Module:");
  setupLabel(dspParamLabel, "DSP Param:");

  setupEditor(idEditor);
  setupEditor(paramEditor);
  setupEditor(textEditor);

  dspModuleCombo.setEditableText(true);
  dspModuleCombo.setColour(juce::ComboBox::backgroundColourId,
                           juce::Colour(0xff2a3a3a));
  dspModuleCombo.setColour(juce::ComboBox::textColourId,
                           juce::Colour(0xffe0e0e0));
  dspModuleCombo.addItem("None", 1);
  dspModuleCombo.addItem("Ultra-Q Filter (2x OS)", 2);
  dspModuleCombo.addItem("Pro Tape Saturation", 3);
  dspModuleCombo.addItem("Granular Clouds v2", 4);
  dspModuleCombo.addItem("Chorus / Ensemble", 5);
  dspModuleCombo.addItem("Valhalla Plate (Modulated)", 6);
  dspModuleCombo.addItem("Analog Delay", 7);
  dspModuleCombo.addItem("Digital Delay", 8);
  dspModuleCombo.addItem("Phaser", 9);
  dspModuleCombo.addItem("Tremolo", 10);
  dspModuleCombo.addListener(this);
  addAndMakeVisible(dspModuleCombo);

  dspParamCombo.setEditableText(true);
  dspParamCombo.setColour(juce::ComboBox::backgroundColourId,
                          juce::Colour(0xff2a3a3a));
  dspParamCombo.setColour(juce::ComboBox::textColourId,
                          juce::Colour(0xffe0e0e0));
  dspParamCombo.addItem("None", 1);
  dspParamCombo.addListener(this);
  addAndMakeVisible(dspParamCombo);

  setupLabel(xLabel, "X:");
  setupLabel(yLabel, "Y:");
  setupLabel(wLabel, "W:");
  setupLabel(hLabel, "H:");
  setupSlider(xSlider, 0, 2000);
  setupSlider(ySlider, 0, 2000);
  setupSlider(wSlider, 10, 500);
  setupSlider(hSlider, 10, 500);

  setupLabel(fontSizeLabel, "Font Size:");
  setupSlider(fontSizeSlider, 8, 48);

  setupLabel(fontLabel, "Font:");
  fontCombo.addItem("Default", 1);
  fontCombo.addItem("Monospace", 2);
  fontCombo.addItem("Sans Serif", 3);
  fontCombo.addItem("Serif", 4);
  fontCombo.setSelectedId(1);
  fontCombo.setColour(juce::ComboBox::backgroundColourId,
                      juce::Colour(0xff2a3a3a));
  fontCombo.setColour(juce::ComboBox::textColourId, juce::Colour(0xffe0e0e0));
  fontCombo.addListener(this);
  addAndMakeVisible(fontCombo);

  setupLabel(textColourLabel, "Text Color:");
  textColourBtn.setButtonText("");
  textColourBtn.setColour(juce::TextButton::buttonColourId,
                          juce::Colours::white);
  textColourBtn.onClick = [this]() { showColourPicker(); };
  addAndMakeVisible(textColourBtn);

  // Knob color buttons
  setupLabel(knobColoursLabel, "Knob Colors:");

  // Color display buttons (just show current colors, clicking opens unified
  // picker)
  knobOuterBtn.setButtonText("Outer");
  knobOuterBtn.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff3a3a4a));
  knobOuterBtn.onClick = [this]() {
    if (onControlChanged && selectedControl)
      onControlChanged(selectedControl, "color");
    editingKnobColour = 1;
    showUnifiedColorPicker();
  };
  addAndMakeVisible(knobOuterBtn);

  knobInnerBtn.setButtonText("Inner");
  knobInnerBtn.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff2a2a3a));
  knobInnerBtn.onClick = [this]() {
    if (onControlChanged && selectedControl)
      onControlChanged(selectedControl, "color");
    editingKnobColour = 2;
    showUnifiedColorPicker();
  };
  addAndMakeVisible(knobInnerBtn);

  knobIndicatorBtn.setButtonText("Line");
  knobIndicatorBtn.setColour(juce::TextButton::buttonColourId,
                             juce::Colour(0xff7ac0a0));
  knobIndicatorBtn.onClick = [this]() {
    if (onControlChanged && selectedControl)
      onControlChanged(selectedControl, "color");
    editingKnobColour = 3;
    showUnifiedColorPicker();
  };
  addAndMakeVisible(knobIndicatorBtn);

  // ON state color buttons
  setupLabel(onColoursLabel, "ON Colors:");

  onOuterBtn.setButtonText("Outer");
  onOuterBtn.setColour(juce::TextButton::buttonColourId,
                       juce::Colour(0xff4a5a4a));
  onOuterBtn.onClick = [this]() {
    if (onControlChanged && selectedControl)
      onControlChanged(selectedControl, "color");
    editingKnobColour = 4;
    showUnifiedColorPicker();
  };
  addAndMakeVisible(onOuterBtn);

  onInnerBtn.setButtonText("Inner");
  onInnerBtn.setColour(juce::TextButton::buttonColourId,
                       juce::Colour(0xff3a4a3a));
  onInnerBtn.onClick = [this]() {
    if (onControlChanged && selectedControl)
      onControlChanged(selectedControl, "color");
    editingKnobColour = 5;
    showUnifiedColorPicker();
  };
  addAndMakeVisible(onInnerBtn);

  onIndicatorBtn.setButtonText("Line");
  onIndicatorBtn.setColour(juce::TextButton::buttonColourId,
                           juce::Colour(0xff90e0b0));
  onIndicatorBtn.onClick = [this]() {
    if (onControlChanged && selectedControl)
      onControlChanged(selectedControl, "color");
    editingKnobColour = 6;
    showUnifiedColorPicker();
  };
  addAndMakeVisible(onIndicatorBtn);

  // Preview ON toggle
  previewOnBtn.setButtonText("Preview ON");
  previewOnBtn.setColour(juce::ToggleButton::textColourId,
                         juce::Colour(0xffa0a0a0));
  previewOnBtn.setColour(juce::ToggleButton::tickColourId,
                         juce::Colour(0xff7ac0a0));
  previewOnBtn.onClick = [this]() {
    if (selectedControl) {
      selectedControl->getData().previewOn = previewOnBtn.getToggleState();
      selectedControl->repaint();
    }
  };
  addAndMakeVisible(previewOnBtn);

  // Unified color picker button
  colorPickerBtn.setButtonText("Color Picker");
  colorPickerBtn.setColour(juce::TextButton::buttonColourId,
                           juce::Colour(0xff4a4a5a));
  colorPickerBtn.onClick = [this]() {
    if (onControlChanged && selectedControl)
      onControlChanged(selectedControl, "color");
    editingKnobColour = 3; // Default to Line/indicator
    showUnifiedColorPicker();
  };
  addAndMakeVisible(colorPickerBtn);

  // Style selector (for sliders and buttons)
  setupLabel(styleLabel, "Style:");
  styleCombo.addItem("Circle", 1);
  styleCombo.addItem("Square", 2);
  styleCombo.addItem("Rectangle", 3);
  styleCombo.setSelectedId(1);
  styleCombo.onChange = [this]() {
    if (selectedControl) {
      auto &data = selectedControl->getData();
      int style = styleCombo.getSelectedId() - 1; // 0, 1, or 2
      if (data.type == ControlType::VerticalSlider ||
          data.type == ControlType::HorizontalSlider) {
        data.thumbStyle = style;
      } else if (data.type == ControlType::ToggleButton) {
        data.buttonShape = style;
      }
      selectedControl->repaint();
      if (onStyleChangedForRow)
        onStyleChangedForRow(style);
      if (onPropertyChanged)
        onPropertyChanged();
    }
  };
  addAndMakeVisible(styleCombo);

  // Orientation selector (for sliders)
  setupLabel(orientationLabel, "Orientation:");
  orientationCombo.addItem("Horizontal", 1);
  orientationCombo.addItem("Vertical", 2);
  orientationCombo.setSelectedId(1);
  orientationCombo.onChange = [this]() {
    if (selectedControl) {
      auto &data = selectedControl->getData();
      bool isHorizontal = orientationCombo.getSelectedId() == 1;
      ControlType newType = isHorizontal ? ControlType::HorizontalSlider
                                         : ControlType::VerticalSlider;

      if (data.type != newType) {
        data.type = newType;
        // Swap width and height
        int oldW = data.bounds.getWidth();
        int oldH = data.bounds.getHeight();
        data.bounds.setSize(oldH, oldW);
        selectedControl->setSize(oldH, oldW);
        selectedControl->repaint();
        if (onPropertyChanged)
          onPropertyChanged();
      }
    }
  };
  addAndMakeVisible(orientationCombo);

  // Track style selector (for sliders)
  setupLabel(trackStyleLabel, "Track:");
  trackStyleCombo.addItem("Rounded", 1);
  trackStyleCombo.addItem("Square", 2);
  trackStyleCombo.setSelectedId(1);
  trackStyleCombo.onChange = [this]() {
    if (selectedControl) {
      auto &data = selectedControl->getData();
      if (data.type == ControlType::VerticalSlider ||
          data.type == ControlType::HorizontalSlider) {
        data.trackStyle = trackStyleCombo.getSelectedId() - 1;
        selectedControl->repaint();
        if (onPropertyChanged)
          onPropertyChanged();
      }
    }
  };
  addAndMakeVisible(trackStyleCombo);

  // Track length slider (for sliders)
  setupLabel(trackLengthLabel, "Length %:");
  setupSlider(trackLengthSlider, 10, 100);
  trackLengthSlider.setValue(100, juce::dontSendNotification);

  // Preset expanded toggle
  presetExpandedBtn.setButtonText("Show Expanded");
  presetExpandedBtn.setColour(juce::ToggleButton::textColourId,
                              juce::Colour(0xffa0a0a0));
  presetExpandedBtn.setColour(juce::ToggleButton::tickColourId,
                              juce::Colour(0xff7ac0a0));
  presetExpandedBtn.onClick = [this]() {
    if (selectedControl &&
        selectedControl->getData().type == ControlType::PresetMenu) {
      selectedControl->getData().presetExpanded =
          presetExpandedBtn.getToggleState();
      // Resize to fit expanded content
      if (presetExpandedBtn.getToggleState()) {
        selectedControl->setSize(selectedControl->getWidth(), 180);
        selectedControl->getData().bounds.setHeight(180);
      } else {
        selectedControl->setSize(selectedControl->getWidth(), 30);
        selectedControl->getData().bounds.setHeight(30);
      }
      selectedControl->repaint();
      if (onPropertyChanged)
        onPropertyChanged();
    }
  };
  addAndMakeVisible(presetExpandedBtn);

  // Save style button - saves to palette
  saveStyleBtn.setButtonText("Save Style");
  saveStyleBtn.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff4a6a5a));
  saveStyleBtn.onClick = [this]() {
    if (selectedControl) {
      auto &data = selectedControl->getData();
      if (onSaveStyle) {
        onSaveStyle(data.knobOuterColour, data.knobInnerColour,
                    data.knobIndicatorColour);
      }
      if (onPaletteChanged) {
        onPaletteChanged(data.knobOuterColour, data.knobInnerColour,
                         data.knobIndicatorColour);
      }
    }
  };
  addAndMakeVisible(saveStyleBtn);

  // Copy Color button - copies colors to palette for new controls
  copyColorBtn.setButtonText("Copy Color");
  copyColorBtn.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff4a5a6a));
  copyColorBtn.onClick = [this]() {
    if (selectedControl) {
      auto &data = selectedControl->getData();
      if (onCopyColorToNewControls) {
        onCopyColorToNewControls(data.knobOuterColour, data.knobInnerColour,
                                 data.knobIndicatorColour);
      }
    }
  };
  addAndMakeVisible(copyColorBtn);

  // Save to Collection button - saves knob style permanently
  saveToCollectionBtn.setButtonText("Save to Collection");
  saveToCollectionBtn.setColour(juce::TextButton::buttonColourId,
                                juce::Colour(0xff5a6a4a));
  saveToCollectionBtn.onClick = [this]() {
    if (selectedControl &&
        selectedControl->getData().type == ControlType::Knob) {
      auto &data = selectedControl->getData();
      // Use the knob's label as the name
      juce::String name = data.labelText.isEmpty() ? "My Knob" : data.labelText;
      if (onSaveKnobToCollection) {
        onSaveKnobToCollection(name, data.knobOuterColour, data.knobInnerColour,
                               data.knobIndicatorColour);
      }
    }
  };
  addAndMakeVisible(saveToCollectionBtn);

  // Size adjustment buttons
  setupLabel(sizeLabel, "Size:");
  sizeMinusBtn.setButtonText("-");
  sizeMinusBtn.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff3a4a4a));
  sizeMinusBtn.onClick = [this]() {
    if (selectedControl) {
      auto &data = selectedControl->getData();
      int newW = juce::jmax(20, data.bounds.getWidth() - 10);
      int newH = juce::jmax(20, data.bounds.getHeight() - 10);
      data.bounds.setSize(newW, newH);
      selectedControl->setSize(newW, newH);
      wSlider.setValue(newW, juce::dontSendNotification);
      hSlider.setValue(newH, juce::dontSendNotification);
      selectedControl->repaint();
    }
  };
  addAndMakeVisible(sizeMinusBtn);

  sizePlusBtn.setButtonText("+");
  sizePlusBtn.setColour(juce::TextButton::buttonColourId,
                        juce::Colour(0xff3a5a4a));
  sizePlusBtn.onClick = [this]() {
    if (selectedControl) {
      auto &data = selectedControl->getData();
      int newW = data.bounds.getWidth() + 10;
      int newH = data.bounds.getHeight() + 10;
      data.bounds.setSize(newW, newH);
      selectedControl->setSize(newW, newH);
      wSlider.setValue(newW, juce::dontSendNotification);
      hSlider.setValue(newH, juce::dontSendNotification);
      selectedControl->repaint();
    }
  };
  addAndMakeVisible(sizePlusBtn);

  // Delete button
  deleteBtn.setButtonText("Delete Control");
  deleteBtn.setColour(juce::TextButton::buttonColourId,
                      juce::Colour(0xff8a3a3a));
  deleteBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
  deleteBtn.onClick = [this]() {
    if (onDeleteControl)
      onDeleteControl();
  };
  addAndMakeVisible(deleteBtn);

  // Project properties
  projectTitleLabel.setText("PROJECT", juce::dontSendNotification);
  projectTitleLabel.setFont(juce::FontOptions(14.0f).withStyle("Bold"));
  projectTitleLabel.setColour(juce::Label::textColourId,
                              juce::Colour(0xff7ac0a0));
  addAndMakeVisible(projectTitleLabel);

  setupLabel(pluginNameLabel, "Plugin Name:");
  setupLabel(companyLabel, "Company:");
  setupEditor(pluginNameEditor);
  setupEditor(companyEditor);

  setupLabel(canvasSizeLabel, "Canvas Size:");
  setupSlider(canvasWSlider, 200, 3000);
  setupSlider(canvasHSlider, 200, 2000);
}

void PropertiesPanel::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(0xff1a2a2a));

  g.setColour(juce::Colour(0xff3a4a4a));
  g.drawHorizontalLine(45, 10, getWidth() - 10);
}

void PropertiesPanel::resized() {
  auto area = getLocalBounds().reduced(10);

  titleLabel.setBounds(area.removeFromTop(35));
  area.removeFromTop(15);

  if (selectedControl == nullptr) {
    noSelectionLabel.setBounds(area.removeFromTop(30));

    // Show project properties when nothing selected
    area.removeFromTop(20);
    projectTitleLabel.setBounds(area.removeFromTop(25));
    area.removeFromTop(10);

    int rowH = 24;
    int gap = 6;
    int labelW = 80;

    auto row = area.removeFromTop(rowH);
    pluginNameLabel.setBounds(row.removeFromLeft(labelW));
    pluginNameEditor.setBounds(row);
    area.removeFromTop(gap);

    row = area.removeFromTop(rowH);
    companyLabel.setBounds(row.removeFromLeft(labelW));
    companyEditor.setBounds(row);
    area.removeFromTop(gap);

    row = area.removeFromTop(rowH);
    canvasSizeLabel.setBounds(row.removeFromLeft(labelW));
    canvasWSlider.setBounds(row.removeFromLeft((row.getWidth() - 10) / 2));
    row.removeFromLeft(10);
    canvasHSlider.setBounds(row);

    // Hide control properties
    idLabel.setVisible(false);
    idEditor.setVisible(false);
    paramLabel.setVisible(false);
    paramEditor.setVisible(false);
    textLabel.setVisible(false);
    textEditor.setVisible(false);
    dspModuleLabel.setVisible(false);
    dspModuleCombo.setVisible(false);
    dspParamLabel.setVisible(false);
    dspParamCombo.setVisible(false);
    xLabel.setVisible(false);
    xSlider.setVisible(false);
    yLabel.setVisible(false);
    ySlider.setVisible(false);
    wLabel.setVisible(false);
    wSlider.setVisible(false);
    hLabel.setVisible(false);
    hSlider.setVisible(false);
    fontSizeLabel.setVisible(false);
    fontSizeSlider.setVisible(false);
    fontLabel.setVisible(false);
    fontCombo.setVisible(false);
    textColourLabel.setVisible(false);
    textColourBtn.setVisible(false);
    sizeLabel.setVisible(false);
    sizeMinusBtn.setVisible(false);
    sizePlusBtn.setVisible(false);
    deleteBtn.setVisible(false);

    noSelectionLabel.setVisible(true);
    projectTitleLabel.setVisible(true);
    pluginNameLabel.setVisible(true);
    pluginNameEditor.setVisible(true);
    companyLabel.setVisible(true);
    companyEditor.setVisible(true);
    canvasSizeLabel.setVisible(true);
    canvasWSlider.setVisible(true);
    canvasHSlider.setVisible(true);
  } else {
    noSelectionLabel.setVisible(false);
    projectTitleLabel.setVisible(false);
    pluginNameLabel.setVisible(false);
    pluginNameEditor.setVisible(false);
    companyLabel.setVisible(false);
    companyEditor.setVisible(false);
    canvasSizeLabel.setVisible(false);
    canvasWSlider.setVisible(false);
    canvasHSlider.setVisible(false);

    // Show control properties
    int rowH = 24;
    int gap = 6;
    int labelW = 70;

    auto row = area.removeFromTop(rowH);
    idLabel.setBounds(row.removeFromLeft(labelW));
    idEditor.setBounds(row);
    area.removeFromTop(gap);

    row = area.removeFromTop(rowH);
    paramLabel.setBounds(row.removeFromLeft(labelW));
    paramEditor.setBounds(row);
    area.removeFromTop(gap);

    row = area.removeFromTop(rowH);
    dspModuleLabel.setBounds(row.removeFromLeft(labelW));
    dspModuleCombo.setBounds(row);
    area.removeFromTop(gap);

    row = area.removeFromTop(rowH);
    dspParamLabel.setBounds(row.removeFromLeft(labelW));
    dspParamCombo.setBounds(row);
    area.removeFromTop(gap);

    row = area.removeFromTop(rowH);
    textLabel.setBounds(row.removeFromLeft(labelW));
    textEditor.setBounds(row);
    area.removeFromTop(gap + 10);

    // Position (2x2)
    row = area.removeFromTop(rowH);
    xLabel.setBounds(row.removeFromLeft(20));
    xSlider.setBounds(row.removeFromLeft((row.getWidth() - 30) / 2));
    row.removeFromLeft(10);
    yLabel.setBounds(row.removeFromLeft(20));
    ySlider.setBounds(row);
    area.removeFromTop(gap);

    row = area.removeFromTop(rowH);
    wLabel.setBounds(row.removeFromLeft(20));
    wSlider.setBounds(row.removeFromLeft((row.getWidth() - 30) / 2));
    row.removeFromLeft(10);
    hLabel.setBounds(row.removeFromLeft(20));
    hSlider.setBounds(row);
    area.removeFromTop(gap + 10);

    // Font
    row = area.removeFromTop(rowH);
    fontSizeLabel.setBounds(row.removeFromLeft(labelW));
    fontSizeSlider.setBounds(row);
    area.removeFromTop(gap);

    row = area.removeFromTop(rowH);
    fontLabel.setBounds(row.removeFromLeft(labelW));
    fontCombo.setBounds(row);
    area.removeFromTop(gap);

    row = area.removeFromTop(rowH);
    textColourLabel.setBounds(row.removeFromLeft(labelW));
    textColourBtn.setBounds(row.removeFromLeft(60));
    area.removeFromTop(gap);

    // Color buttons (show for all controls that use colors)
    bool showColors = selectedControl != nullptr;
    bool isButton =
        selectedControl &&
        (selectedControl->getData().type == ControlType::ToggleButton ||
         selectedControl->getData().type == ControlType::TextButton);

    knobColoursLabel.setVisible(showColors);
    knobOuterBtn.setVisible(showColors);
    knobInnerBtn.setVisible(showColors);
    knobIndicatorBtn.setVisible(showColors);
    saveStyleBtn.setVisible(showColors);
    colorPickerBtn.setVisible(showColors);

    // ON state colors only for buttons
    onColoursLabel.setVisible(isButton);
    onOuterBtn.setVisible(isButton);
    onInnerBtn.setVisible(isButton);
    onIndicatorBtn.setVisible(isButton);
    previewOnBtn.setVisible(isButton);

    if (showColors) {
      auto &data = selectedControl->getData();

      // OFF state colors
      row = area.removeFromTop(rowH);
      knobColoursLabel.setBounds(row.removeFromLeft(labelW));
      knobColoursLabel.setText(isButton ? "OFF:" : "Colors:",
                               juce::dontSendNotification);
      int btnW = (row.getWidth() - 10) / 3;
      knobOuterBtn.setBounds(row.removeFromLeft(btnW));
      row.removeFromLeft(5);
      knobInnerBtn.setBounds(row.removeFromLeft(btnW));
      row.removeFromLeft(5);
      knobIndicatorBtn.setBounds(row);

      knobOuterBtn.setColour(juce::TextButton::buttonColourId,
                             data.knobOuterColour);
      knobInnerBtn.setColour(juce::TextButton::buttonColourId,
                             data.knobInnerColour);
      knobIndicatorBtn.setColour(juce::TextButton::buttonColourId,
                                 data.knobIndicatorColour);
      area.removeFromTop(gap);

      // ON state colors (buttons only)
      if (isButton) {
        row = area.removeFromTop(rowH);
        onColoursLabel.setBounds(row.removeFromLeft(labelW));
        onOuterBtn.setBounds(row.removeFromLeft(btnW));
        row.removeFromLeft(5);
        onInnerBtn.setBounds(row.removeFromLeft(btnW));
        row.removeFromLeft(5);
        onIndicatorBtn.setBounds(row);

        onOuterBtn.setColour(juce::TextButton::buttonColourId,
                             data.onOuterColour);
        onInnerBtn.setColour(juce::TextButton::buttonColourId,
                             data.onInnerColour);
        onIndicatorBtn.setColour(juce::TextButton::buttonColourId,
                                 data.onIndicatorColour);
        area.removeFromTop(gap);

        // Preview toggle
        previewOnBtn.setBounds(area.removeFromTop(rowH));
        previewOnBtn.setToggleState(data.previewOn, juce::dontSendNotification);
        area.removeFromTop(gap);
      }

      // Unified Color Picker button
      colorPickerBtn.setBounds(area.removeFromTop(rowH));
      area.removeFromTop(gap);

      // Style selector (for sliders and toggle buttons)
      bool showStyle =
          selectedControl && (data.type == ControlType::VerticalSlider ||
                              data.type == ControlType::HorizontalSlider ||
                              data.type == ControlType::ToggleButton);
      bool isSlider = data.type == ControlType::VerticalSlider ||
                      data.type == ControlType::HorizontalSlider;

      styleLabel.setVisible(showStyle);
      styleCombo.setVisible(showStyle);
      trackStyleLabel.setVisible(isSlider);
      trackStyleCombo.setVisible(isSlider);
      trackLengthLabel.setVisible(isSlider);
      trackLengthSlider.setVisible(isSlider);
      orientationLabel.setVisible(isSlider);
      orientationCombo.setVisible(isSlider);

      if (showStyle) {
        row = area.removeFromTop(rowH);
        styleLabel.setBounds(row.removeFromLeft(labelW));
        styleCombo.setBounds(row);

        // Set current style
        if (data.type == ControlType::ToggleButton) {
          styleCombo.setSelectedId(data.buttonShape + 1,
                                   juce::dontSendNotification);
        } else {
          styleCombo.setSelectedId(data.thumbStyle + 1,
                                   juce::dontSendNotification);
        }
        area.removeFromTop(gap);

        // Orientation and Track style (sliders only)
        if (isSlider) {
          // Orientation
          row = area.removeFromTop(rowH);
          orientationLabel.setBounds(row.removeFromLeft(labelW));
          orientationCombo.setBounds(row);
          orientationCombo.setSelectedId(
              data.type == ControlType::HorizontalSlider ? 1 : 2,
              juce::dontSendNotification);
          area.removeFromTop(gap);

          // Track style
          row = area.removeFromTop(rowH);
          trackStyleLabel.setBounds(row.removeFromLeft(labelW));
          trackStyleCombo.setBounds(row);
          trackStyleCombo.setSelectedId(data.trackStyle + 1,
                                        juce::dontSendNotification);
          area.removeFromTop(gap);

          // Track length slider
          row = area.removeFromTop(rowH);
          trackLengthLabel.setBounds(row.removeFromLeft(labelW));
          trackLengthSlider.setBounds(row);
          trackLengthSlider.setValue(data.trackLength,
                                     juce::dontSendNotification);
          area.removeFromTop(gap);
        }
      }

      // Preset menu options
      bool isPresetMenu = data.type == ControlType::PresetMenu;
      presetExpandedBtn.setVisible(isPresetMenu);
      if (isPresetMenu) {
        presetExpandedBtn.setBounds(area.removeFromTop(rowH));
        presetExpandedBtn.setToggleState(data.presetExpanded,
                                         juce::dontSendNotification);
        area.removeFromTop(gap);
      }

      // Save Style button
      saveStyleBtn.setBounds(area.removeFromTop(rowH));
      area.removeFromTop(gap);

      // Copy Color button (all controls)
      copyColorBtn.setVisible(true);
      copyColorBtn.setBounds(area.removeFromTop(rowH));
      area.removeFromTop(gap);

      // Save to Collection button (knobs only)
      bool isKnob = data.type == ControlType::Knob;
      saveToCollectionBtn.setVisible(isKnob);
      if (isKnob) {
        saveToCollectionBtn.setBounds(area.removeFromTop(rowH));
        area.removeFromTop(gap);
      }
    } else {
      styleLabel.setVisible(false);
      styleCombo.setVisible(false);
      trackStyleLabel.setVisible(false);
      trackStyleCombo.setVisible(false);
      trackLengthLabel.setVisible(false);
      trackLengthSlider.setVisible(false);
      orientationLabel.setVisible(false);
      orientationCombo.setVisible(false);
      presetExpandedBtn.setVisible(false);
      colorPickerBtn.setVisible(false);
      copyColorBtn.setVisible(false);
      saveToCollectionBtn.setVisible(false);
    }

    // Size +/- buttons
    row = area.removeFromTop(rowH);
    sizeLabel.setBounds(row.removeFromLeft(labelW));
    sizeMinusBtn.setBounds(row.removeFromLeft(40));
    row.removeFromLeft(5);
    sizePlusBtn.setBounds(row.removeFromLeft(40));
    sizeLabel.setVisible(true);
    sizeMinusBtn.setVisible(true);
    sizePlusBtn.setVisible(true);
    area.removeFromTop(gap + 10);

    // Delete button
    deleteBtn.setBounds(area.removeFromTop(30));
    deleteBtn.setVisible(true);

    idLabel.setVisible(true);
    idEditor.setVisible(true);
    paramLabel.setVisible(true);
    paramEditor.setVisible(true);
    textLabel.setVisible(true);
    textEditor.setVisible(true);
    dspModuleLabel.setVisible(true);
    dspModuleCombo.setVisible(true);
    dspParamLabel.setVisible(true);
    dspParamCombo.setVisible(true);
    xLabel.setVisible(true);
    xSlider.setVisible(true);
    yLabel.setVisible(true);
    ySlider.setVisible(true);
    wLabel.setVisible(true);
    wSlider.setVisible(true);
    hLabel.setVisible(true);
    hSlider.setVisible(true);
    fontSizeLabel.setVisible(true);
    fontSizeSlider.setVisible(true);
    fontLabel.setVisible(true);
    fontCombo.setVisible(true);
    textColourLabel.setVisible(true);
    textColourBtn.setVisible(true);
  }
}

void PropertiesPanel::setSelectedControl(DraggableControl *ctrl) {
  selectedControl = ctrl;
  if (selectedControl) {
    previousState = selectedControl->getData(); // Save state for undo tracking
    trackingChanges = true;
  } else {
    trackingChanges = false;
  }
  updateFromControl();
  resized();
  repaint();
}

void PropertiesPanel::setProjectData(ProjectData *project) {
  projectData = project;
  if (project) {
    pluginNameEditor.setText(project->pluginName, false);
    companyEditor.setText(project->companyName, false);
    canvasWSlider.setValue(project->canvasWidth, juce::dontSendNotification);
    canvasHSlider.setValue(project->canvasHeight, juce::dontSendNotification);
  }
}

void PropertiesPanel::updateFromControl() {
  if (!selectedControl)
    return;

  auto &data = selectedControl->getData();
  idEditor.setText(data.id, false);
  paramEditor.setText(data.parameterName, false);
  textEditor.setText(data.labelText, false);
  dspModuleCombo.setText(data.targetDSPModule, juce::dontSendNotification);
  updateDspParamCombo(data.targetDSPModule);
  dspParamCombo.setText(data.targetDSPParam, juce::dontSendNotification);
  xSlider.setValue(data.bounds.getX(), juce::dontSendNotification);
  ySlider.setValue(data.bounds.getY(), juce::dontSendNotification);
  wSlider.setValue(data.bounds.getWidth(), juce::dontSendNotification);
  hSlider.setValue(data.bounds.getHeight(), juce::dontSendNotification);
  fontSizeSlider.setValue(data.fontSize, juce::dontSendNotification);
  currentTextColour = data.textColour;
  textColourBtn.setColour(juce::TextButton::buttonColourId, currentTextColour);
}

void PropertiesPanel::updateControlFromUI() {
  if (!selectedControl)
    return;

  auto &data = selectedControl->getData();
  data.parameterName = paramEditor.getText();
  data.labelText = textEditor.getText();
  data.targetDSPModule = dspModuleCombo.getText();
  data.targetDSPParam = dspParamCombo.getText();
  data.bounds =
      juce::Rectangle<int>((int)xSlider.getValue(), (int)ySlider.getValue(),
                           (int)wSlider.getValue(), (int)hSlider.getValue());
  data.fontSize = (float)fontSizeSlider.getValue();
  data.textColour = currentTextColour;

  selectedControl->setBounds(data.bounds);
  selectedControl->repaint();

  if (onPropertyChanged)
    onPropertyChanged();
}

void PropertiesPanel::textEditorTextChanged(juce::TextEditor &ed) {
  if (&ed == &pluginNameEditor && projectData) {
    projectData->pluginName = pluginNameEditor.getText();
  } else if (&ed == &companyEditor && projectData) {
    projectData->companyName = companyEditor.getText();
  } else {
    updateControlFromUI();
  }
}

void PropertiesPanel::sliderValueChanged(juce::Slider *s) {
  static bool sliderStarted = false;

  if (s == &canvasWSlider || s == &canvasHSlider) {
    if (projectData) {
      projectData->canvasWidth = (int)canvasWSlider.getValue();
      projectData->canvasHeight = (int)canvasHSlider.getValue();
      if (onPropertyChanged)
        onPropertyChanged();
    }
  } else if (s == &fontSizeSlider) {
    // Only update font size, don't touch bounds
    if (selectedControl) {
      if (!sliderStarted && onControlChanged) {
        onControlChanged(selectedControl, "property");
        sliderStarted = true;
      }
      selectedControl->getData().fontSize = (float)fontSizeSlider.getValue();
      selectedControl->repaint();
      if (onPropertyChanged)
        onPropertyChanged();
    }
  } else if (s == &trackLengthSlider) {
    // Update track length for sliders
    if (selectedControl) {
      if (!sliderStarted && onControlChanged) {
        onControlChanged(selectedControl, "property");
        sliderStarted = true;
      }
      selectedControl->getData().trackLength =
          (float)trackLengthSlider.getValue();
      selectedControl->repaint();
      if (onPropertyChanged)
        onPropertyChanged();
    }
  } else if (s == &xSlider || s == &ySlider) {
    // Position sliders
    if (selectedControl) {
      if (!sliderStarted && onControlChanged) {
        onControlChanged(selectedControl, "position");
        sliderStarted = true;
      }
      auto &data = selectedControl->getData();
      data.bounds = juce::Rectangle<int>(
          (int)xSlider.getValue(), (int)ySlider.getValue(),
          (int)wSlider.getValue(), (int)hSlider.getValue());
      selectedControl->setBounds(data.bounds);
      selectedControl->repaint();
      if (onPropertyChanged)
        onPropertyChanged();
    }
  } else if (s == &wSlider || s == &hSlider) {
    // Size sliders
    if (selectedControl) {
      if (!sliderStarted && onControlChanged) {
        onControlChanged(selectedControl, "size");
        sliderStarted = true;
      }
      auto &data = selectedControl->getData();
      data.bounds = juce::Rectangle<int>(
          (int)xSlider.getValue(), (int)ySlider.getValue(),
          (int)wSlider.getValue(), (int)hSlider.getValue());
      selectedControl->setBounds(data.bounds);
      selectedControl->repaint();
      if (onPropertyChanged)
        onPropertyChanged();
    }
  }

  // Reset flag when slider is released
  if (!s->isMouseButtonDown()) {
    sliderStarted = false;
  }
}

void PropertiesPanel::comboBoxChanged(juce::ComboBox *box) {
  if (selectedControl) {
    if (box == &fontCombo) {
      int id = fontCombo.getSelectedId();
      switch (id) {
      case 1:
        selectedControl->getData().fontName = "Default";
        break;
      case 2:
        selectedControl->getData().fontName =
            juce::Font::getDefaultMonospacedFontName();
        break;
      case 3:
        selectedControl->getData().fontName =
            juce::Font::getDefaultSansSerifFontName();
        break;
      case 4:
        selectedControl->getData().fontName =
            juce::Font::getDefaultSerifFontName();
        break;
      }
      selectedControl->repaint();
    } else if (box == &dspModuleCombo || box == &dspParamCombo) {
      if (box == &dspModuleCombo) {
        juce::String newModule = dspModuleCombo.getText();
        updateDspParamCombo(newModule);

        // If the old param text is not in the new combo list, default to "None"
        bool validParam = false;
        juce::String currentParam = selectedControl->getData().targetDSPParam;
        for (int i = 0; i < dspParamCombo.getNumItems(); ++i) {
          if (dspParamCombo.getItemText(i) == currentParam) {
            validParam = true;
            break;
          }
        }

        if (!validParam && dspParamCombo.getNumItems() > 0) {
          dspParamCombo.setText(dspParamCombo.getItemText(0),
                                juce::dontSendNotification);
        }
      }
      updateControlFromUI();
    }
  }
}

void PropertiesPanel::showColourPicker() {
  editingKnobColour = 0; // 0 = text colour
  auto *colourSelector =
      new juce::ColourSelector(juce::ColourSelector::showColourAtTop |
                               juce::ColourSelector::showSliders |
                               juce::ColourSelector::showColourspace);
  colourSelector->setCurrentColour(currentTextColour);
  colourSelector->setSize(300, 400);
  colourSelector->addChangeListener(this);

  juce::CallOutBox::launchAsynchronously(
      std::unique_ptr<juce::Component>(colourSelector),
      textColourBtn.getScreenBounds(), nullptr);
}

void PropertiesPanel::changeListenerCallback(juce::ChangeBroadcaster *source) {
  static bool isFirstChange =
      true; // Track if this is first color change in a drag operation

  if (auto *cs = dynamic_cast<juce::ColourSelector *>(source)) {
    if (selectedControl) {
      // Save state BEFORE first change for undo
      if (isFirstChange && trackingChanges) {
        previousState = selectedControl->getData();
        isFirstChange = false;
      }

      auto &data = selectedControl->getData();
      juce::Colour newColour = cs->getCurrentColour();

      // Apply color based on which button was clicked
      if (editingKnobColour == 0) {
        // Text color
        data.textColour = newColour;
        currentTextColour = newColour;
        textColourBtn.setColour(juce::TextButton::buttonColourId, newColour);
      } else if (editingKnobColour == 1) {
        data.knobOuterColour = newColour;
        knobOuterBtn.setColour(juce::TextButton::buttonColourId, newColour);
      } else if (editingKnobColour == 2) {
        data.knobInnerColour = newColour;
        knobInnerBtn.setColour(juce::TextButton::buttonColourId, newColour);
      } else if (editingKnobColour == 3) {
        data.knobIndicatorColour = newColour;
        knobIndicatorBtn.setColour(juce::TextButton::buttonColourId, newColour);
      } else if (editingKnobColour == 4) {
        data.onOuterColour = newColour;
        onOuterBtn.setColour(juce::TextButton::buttonColourId, newColour);
      } else if (editingKnobColour == 5) {
        data.onInnerColour = newColour;
        onInnerBtn.setColour(juce::TextButton::buttonColourId, newColour);
      } else if (editingKnobColour == 6) {
        data.onIndicatorColour = newColour;
        onIndicatorBtn.setColour(juce::TextButton::buttonColourId, newColour);
      }

      selectedControl->repaint();
      if (onPropertyChanged)
        onPropertyChanged();

      // Notify that palette colors changed
      if (onPaletteChanged) {
        onPaletteChanged(data.knobOuterColour, data.knobInnerColour,
                         data.knobIndicatorColour);
      }
    }
  }
}

void PropertiesPanel::showUnifiedColorPicker() {
  if (!selectedControl)
    return;

  // Create a component that contains color selector + Outer/Inner/Line buttons
  class UnifiedColorPicker : public juce::Component,
                             public juce::ChangeListener {
  public:
    PropertiesPanel &panel;
    juce::ColourSelector colorSelector;
    juce::TextButton outerBtn, innerBtn, lineBtn;
    juce::TextButton copyToOuterBtn, copyToInnerBtn, copyToLineBtn, swapBtn;
    int currentTarget = 3; // 1=outer, 2=inner, 3=line

    UnifiedColorPicker(PropertiesPanel &p, int initialTarget)
        : panel(p), colorSelector(juce::ColourSelector::showColourAtTop |
                                  juce::ColourSelector::showSliders |
                                  juce::ColourSelector::showColourspace),
          currentTarget(initialTarget) {

      addAndMakeVisible(colorSelector);
      colorSelector.addChangeListener(this);

      // Setup target buttons
      outerBtn.setButtonText("Outer");
      outerBtn.onClick = [this]() { selectTarget(1); };
      addAndMakeVisible(outerBtn);

      innerBtn.setButtonText("Inner");
      innerBtn.onClick = [this]() { selectTarget(2); };
      addAndMakeVisible(innerBtn);

      lineBtn.setButtonText("Line");
      lineBtn.onClick = [this]() { selectTarget(3); };
      addAndMakeVisible(lineBtn);

      // Copy/Swap buttons
      copyToOuterBtn.setButtonText("-> Outer");
      copyToOuterBtn.onClick = [this]() { copyCurrentColorTo(1); };
      addAndMakeVisible(copyToOuterBtn);

      copyToInnerBtn.setButtonText("-> Inner");
      copyToInnerBtn.onClick = [this]() { copyCurrentColorTo(2); };
      addAndMakeVisible(copyToInnerBtn);

      copyToLineBtn.setButtonText("-> Line");
      copyToLineBtn.onClick = [this]() { copyCurrentColorTo(3); };
      addAndMakeVisible(copyToLineBtn);

      swapBtn.setButtonText("Swap All");
      swapBtn.onClick = [this]() { swapOuterAndLine(); };
      addAndMakeVisible(swapBtn);

      selectTarget(initialTarget);
      setSize(280, 440);
    }

    void copyCurrentColorTo(int targetSlot) {
      if (!panel.selectedControl)
        return;
      auto &data = panel.selectedControl->getData();
      juce::Colour currentColor = colorSelector.getCurrentColour();

      switch (targetSlot) {
      case 1:
        data.knobOuterColour = currentColor;
        panel.knobOuterBtn.setColour(juce::TextButton::buttonColourId,
                                     currentColor);
        break;
      case 2:
        data.knobInnerColour = currentColor;
        panel.knobInnerBtn.setColour(juce::TextButton::buttonColourId,
                                     currentColor);
        break;
      case 3:
        data.knobIndicatorColour = currentColor;
        panel.knobIndicatorBtn.setColour(juce::TextButton::buttonColourId,
                                         currentColor);
        break;
      }
      panel.selectedControl->repaint();
      if (panel.onPropertyChanged)
        panel.onPropertyChanged();
      if (panel.onPaletteChanged) {
        panel.onPaletteChanged(data.knobOuterColour, data.knobInnerColour,
                               data.knobIndicatorColour);
      }
    }

    void swapOuterAndLine() {
      if (!panel.selectedControl)
        return;
      auto &data = panel.selectedControl->getData();

      // Swap outer and line colors
      std::swap(data.knobOuterColour, data.knobIndicatorColour);

      panel.knobOuterBtn.setColour(juce::TextButton::buttonColourId,
                                   data.knobOuterColour);
      panel.knobIndicatorBtn.setColour(juce::TextButton::buttonColourId,
                                       data.knobIndicatorColour);

      // Update the color selector to show the new color for current target
      selectTarget(currentTarget);

      panel.selectedControl->repaint();
      if (panel.onPropertyChanged)
        panel.onPropertyChanged();
      if (panel.onPaletteChanged) {
        panel.onPaletteChanged(data.knobOuterColour, data.knobInnerColour,
                               data.knobIndicatorColour);
      }
    }

    void selectTarget(int target) {
      currentTarget = target;
      panel.editingKnobColour = target;

      // Update button colors to show selection
      auto selectedCol = juce::Colour(0xff7ac0a0);
      auto normalCol = juce::Colour(0xff4a4a5a);

      outerBtn.setColour(juce::TextButton::buttonColourId,
                         target == 1 ? selectedCol : normalCol);
      innerBtn.setColour(juce::TextButton::buttonColourId,
                         target == 2 ? selectedCol : normalCol);
      lineBtn.setColour(juce::TextButton::buttonColourId,
                        target == 3 ? selectedCol : normalCol);

      // Update color selector to show current color for this target
      if (panel.selectedControl) {
        auto &data = panel.selectedControl->getData();
        juce::Colour c;
        switch (target) {
        case 1:
          c = data.knobOuterColour;
          break;
        case 2:
          c = data.knobInnerColour;
          break;
        case 3:
          c = data.knobIndicatorColour;
          break;
        default:
          c = data.knobIndicatorColour;
        }
        colorSelector.setCurrentColour(c);
      }
    }

    void resized() override {
      auto area = getLocalBounds().reduced(5);

      // Target buttons at top (Outer, Inner, Line)
      auto btnRow = area.removeFromTop(28);
      int btnW = (btnRow.getWidth() - 10) / 3;
      outerBtn.setBounds(btnRow.removeFromLeft(btnW));
      btnRow.removeFromLeft(5);
      innerBtn.setBounds(btnRow.removeFromLeft(btnW));
      btnRow.removeFromLeft(5);
      lineBtn.setBounds(btnRow);

      area.removeFromTop(5);

      // Copy buttons row (copy current color to target)
      auto copyRow = area.removeFromTop(24);
      int copyBtnW = (copyRow.getWidth() - 15) / 4;
      copyToOuterBtn.setBounds(copyRow.removeFromLeft(copyBtnW));
      copyRow.removeFromLeft(5);
      copyToInnerBtn.setBounds(copyRow.removeFromLeft(copyBtnW));
      copyRow.removeFromLeft(5);
      copyToLineBtn.setBounds(copyRow.removeFromLeft(copyBtnW));
      copyRow.removeFromLeft(5);
      swapBtn.setBounds(copyRow);

      area.removeFromTop(5);

      // Color selector fills rest
      colorSelector.setBounds(area);
    }

    void changeListenerCallback(juce::ChangeBroadcaster *) override {
      // Apply color change
      if (panel.selectedControl) {
        auto &data = panel.selectedControl->getData();
        juce::Colour newColour = colorSelector.getCurrentColour();

        switch (currentTarget) {
        case 1:
          data.knobOuterColour = newColour;
          panel.knobOuterBtn.setColour(juce::TextButton::buttonColourId,
                                       newColour);
          break;
        case 2:
          data.knobInnerColour = newColour;
          panel.knobInnerBtn.setColour(juce::TextButton::buttonColourId,
                                       newColour);
          break;
        case 3:
          data.knobIndicatorColour = newColour;
          panel.knobIndicatorBtn.setColour(juce::TextButton::buttonColourId,
                                           newColour);
          break;
        }

        panel.selectedControl->repaint();

        // Update projectData with the new colors
        if (panel.projectData) {
          for (auto &ctrl : panel.projectData->controls) {
            if (ctrl.id == data.id) {
              ctrl = data; // Copy all data back to projectData
              break;
            }
          }
        }

        if (panel.onPropertyChanged)
          panel.onPropertyChanged();

        if (panel.onPaletteChanged) {
          panel.onPaletteChanged(data.knobOuterColour, data.knobInnerColour,
                                 data.knobIndicatorColour);
        }
      }
    }

    ~UnifiedColorPicker() override {
      // Reset firstChange flag when picker closes
      // This allows next color change to be tracked
    }
  };

  auto *picker = new UnifiedColorPicker(*this, editingKnobColour);
  juce::CallOutBox::launchAsynchronously(
      std::unique_ptr<juce::Component>(picker),
      colorPickerBtn.getScreenBounds(), nullptr);
}

void PropertiesPanel::applyPickedColor(juce::Colour color) {
  if (selectedControl) {
    // Apply to indicator color (accent) by default
    selectedControl->getData().knobIndicatorColour = color;
    knobIndicatorBtn.setColour(juce::TextButton::buttonColourId, color);
    selectedControl->repaint();

    if (onPaletteChanged) {
      auto &data = selectedControl->getData();
      onPaletteChanged(data.knobOuterColour, data.knobInnerColour,
                       data.knobIndicatorColour);
    }
  }
}

void PropertiesPanel::updateDspParamCombo(const juce::String &moduleName) {
  dspParamCombo.clear(juce::dontSendNotification);
  dspParamCombo.addItem("None", 1);

  if (moduleName == "Ultra-Q Filter (2x OS)") {
    dspParamCombo.addItem("Cutoff", 2);
    dspParamCombo.addItem("Resonance", 3);
  } else if (moduleName == "Pro Tape Saturation") {
    dspParamCombo.addItem("Drive", 2);
    dspParamCombo.addItem("Mix", 3);
  } else if (moduleName == "Granular Clouds v2") {
    dspParamCombo.addItem("Position", 2);
    dspParamCombo.addItem("Size", 3);
    dspParamCombo.addItem("Density", 4);
    dspParamCombo.addItem("Mix", 5);
  } else if (moduleName == "Chorus / Ensemble") {
    dspParamCombo.addItem("Rate", 2);
    dspParamCombo.addItem("Depth", 3);
    dspParamCombo.addItem("Mix", 4);
  } else if (moduleName == "Valhalla Plate (Modulated)") {
    dspParamCombo.addItem("Decay", 2);
    dspParamCombo.addItem("Damp", 3);
    dspParamCombo.addItem("Mod", 4);
    dspParamCombo.addItem("Pre-Delay", 5);
    dspParamCombo.addItem("Mix", 6);
  } else if (moduleName == "Analog Delay") {
    dspParamCombo.addItem("Time", 2);
    dspParamCombo.addItem("Feedback", 3);
    dspParamCombo.addItem("Warmth/Tone", 4);
    dspParamCombo.addItem("Mix", 5);
  } else if (moduleName == "Digital Delay") {
    dspParamCombo.addItem("Time", 2);
    dspParamCombo.addItem("Feedback", 3);
    dspParamCombo.addItem("Mix", 4);
  } else if (moduleName == "Phaser") {
    dspParamCombo.addItem("Rate", 2);
    dspParamCombo.addItem("Depth", 3);
    dspParamCombo.addItem("Feedback", 4);
    dspParamCombo.addItem("Centre Freq", 5);
    dspParamCombo.addItem("Mix", 6);
  } else if (moduleName == "Tremolo") {
    dspParamCombo.addItem("Rate", 2);
    dspParamCombo.addItem("Depth", 3);
    dspParamCombo.addItem("Mix", 4);
  }
}
