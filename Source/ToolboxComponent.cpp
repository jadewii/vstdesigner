#include "ToolboxComponent.h"

ToolboxComponent::ToolboxComponent() {
  // Load saved palettes, knob styles, and knob collection from file
  loadPalettesFromFile();
  loadSavedKnobStyles();
  loadKnobCollectionFromFile();

  titleLabel.setText("TOOLBOX", juce::dontSendNotification);
  titleLabel.setFont(juce::FontOptions(16.0f).withStyle("Bold"));
  titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff7ac0a0));
  titleLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(titleLabel);

  auto setupBtn = [this](juce::TextButton &btn, const juce::String &text) {
    btn.setButtonText(text);
    btn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a3a3a));
    btn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe0e0e0));
    addAndMakeVisible(btn);
  };

  // Control buttons
  setupBtn(knobBtn, "Knob");
  setupBtn(hSliderBtn, "H-Slider");
  setupBtn(vSliderBtn, "V-Slider");
  setupBtn(toggleBtn, "Toggle");
  setupBtn(textBtn, "Button");
  setupBtn(labelBtn, "Label");

  knobBtn.onClick = [this]() {
    if (onControlSelected)
      onControlSelected(ControlType::Knob);
  };
  hSliderBtn.onClick = [this]() {
    if (onControlSelected)
      onControlSelected(ControlType::HorizontalSlider);
  };
  vSliderBtn.onClick = [this]() {
    if (onControlSelected)
      onControlSelected(ControlType::VerticalSlider);
  };
  toggleBtn.onClick = [this]() {
    if (onControlSelected)
      onControlSelected(ControlType::ToggleButton);
  };
  textBtn.onClick = [this]() {
    if (onControlSelected)
      onControlSelected(ControlType::TextButton);
  };
  labelBtn.onClick = [this]() {
    if (onControlSelected)
      onControlSelected(ControlType::Label);
  };

  // Zoom selector
  zoomLabel.setText("Zoom:", juce::dontSendNotification);
  zoomLabel.setColour(juce::Label::textColourId, juce::Colour(0xffa0a0a0));
  addAndMakeVisible(zoomLabel);

  zoomSelector.addItem("50%", 1);
  zoomSelector.addItem("75%", 2);
  zoomSelector.addItem("100%", 3);
  zoomSelector.setSelectedId(3, juce::dontSendNotification);
  zoomSelector.setColour(juce::ComboBox::backgroundColourId,
                         juce::Colour(0xff2a3a3a));
  zoomSelector.setColour(juce::ComboBox::textColourId,
                         juce::Colour(0xffe0e0e0));
  zoomSelector.onChange = [this]() {
    int id = zoomSelector.getSelectedId();
    int zoom = (id == 1) ? 50 : (id == 2) ? 75 : 100;
    if (onZoomChanged)
      onZoomChanged(zoom);
  };
  addAndMakeVisible(zoomSelector);

  // File buttons
  setupBtn(loadBgBtn, "Load Background");
  setupBtn(loadKnobFolderBtn, "Knob Folder...");
  setupBtn(saveBtn, "Save Project");
  setupBtn(loadBtn, "Load Project");

  loadBgBtn.onClick = [this]() {
    if (onLoadBackground)
      onLoadBackground();
  };
  loadKnobFolderBtn.onClick = [this]() {
    if (onLoadKnobFolder)
      onLoadKnobFolder();
  };
  saveBtn.onClick = [this]() {
    if (onSaveProject)
      onSaveProject();
  };
  loadBtn.onClick = [this]() {
    if (onLoadProject)
      onLoadProject();
  };
  // Row presets
  rowsLabel.setText("ADD ROWS", juce::dontSendNotification);
  rowsLabel.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
  rowsLabel.setColour(juce::Label::textColourId, juce::Colour(0xff7ac0a0));
  addAndMakeVisible(rowsLabel);

  auto setupRowBtn = [this](juce::TextButton &btn, const juce::String &text,
                            const juce::String &rowType) {
    btn.setButtonText(text);
    btn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a4a4a));
    btn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe0e0e0));
    btn.onClick = [this, rowType]() {
      if (onApplyTemplate)
        onApplyTemplate(rowType);
    };
    addAndMakeVisible(btn);
  };

  setupRowBtn(row1Btn, "1 Knob", "knobs1");
  setupRowBtn(row2Btn, "2 Knobs", "knobs2");
  setupRowBtn(row4Btn, "4 Knobs", "knobs4");
  setupRowBtn(row6Btn, "6 Knobs", "knobs6");
  setupRowBtn(sliderRow1Btn, "1 Slider", "sliders1");
  setupRowBtn(sliderRow2Btn, "2 Sliders", "sliders2");

  clearBtn.setButtonText("Clear All");
  clearBtn.setColour(juce::TextButton::buttonColourId,
                     juce::Colour(0xff5a3a3a));
  clearBtn.setColour(juce::TextButton::textColourOffId,
                     juce::Colour(0xffe0e0e0));
  clearBtn.onClick = [this]() {
    if (onApplyTemplate)
      onApplyTemplate("clear");
  };
  addAndMakeVisible(clearBtn);

  setupRowBtn(randomBtn, "Random", "random");
  setupRowBtn(lofiverbBtn, "LOFIVERB \u2605", "lofiverb");
  lofiverbBtn.setColour(juce::TextButton::buttonColourId,
                        juce::Colour(0xff4a2a5a));

  loadBgBtn.setButtonText("Load Background");
  loadBgBtn.setColour(juce::TextButton::buttonColourId,
                      juce::Colour(0xff3a5a5a));
  loadBgBtn.onClick = [this]() {
    if (onLoadBackground)
      onLoadBackground();
  };
  addAndMakeVisible(loadBgBtn);

  // Undo/Redo buttons
  undoBtn.setButtonText("Undo");
  undoBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff5a3a3a));
  undoBtn.onClick = [this]() {
    DBG("Undo button clicked!");
    if (onUndo) {
      DBG("Calling onUndo callback");
      onUndo();
    } else {
      DBG("onUndo callback is null!");
    }
  };
  addAndMakeVisible(undoBtn);

  redoBtn.setButtonText(">");
  redoBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3a4a4a));
  redoBtn.onClick = [this]() {
    if (onRedo)
      onRedo();
  };
  addAndMakeVisible(redoBtn);

  presetMenuBtn.setButtonText("Preset Menu");
  presetMenuBtn.setColour(juce::TextButton::buttonColourId,
                          juce::Colour(0xff4a4a5a));
  presetMenuBtn.onClick = [this]() {
    if (onDesignPresetMenu)
      onDesignPresetMenu();
  };
  addAndMakeVisible(presetMenuBtn);

  // Plugin Generator button (Phase 3)
  exportToPluginBtn.setButtonText("Export Plugin");
  exportToPluginBtn.setColour(juce::TextButton::buttonColourId,
                              juce::Colour(0xff8a3a8a));
  exportToPluginBtn.setColour(juce::TextButton::textColourOffId,
                              juce::Colour(0xffffe0ff));
  exportToPluginBtn.onClick = [this]() {
    if (onExportToPlugin)
      onExportToPlugin();
  };
  addAndMakeVisible(exportToPluginBtn);

  // Audio Transport Controls
  audioSectionLabel.setText("AUDIO PREVIEW", juce::dontSendNotification);
  audioSectionLabel.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
  audioSectionLabel.setColour(juce::Label::textColourId,
                              juce::Colour(0xff7ac0a0));
  addAndMakeVisible(audioSectionLabel);

  editModeBtn.setButtonText("Edit Mode");
  editModeBtn.setColour(juce::TextButton::buttonColourId,
                        juce::Colour(0xff3a6a8a));
  editModeBtn.setColour(juce::TextButton::textColourOffId,
                        juce::Colours::white);
  editModeBtn.onClick = [this]() {
    editModeBtn.setColour(juce::TextButton::buttonColourId,
                          juce::Colour(0xff3a6a8a));
    previewModeBtn.setColour(juce::TextButton::buttonColourId,
                             juce::Colour(0xff2a3a3a));
    if (onLiveModeToggled)
      onLiveModeToggled(false);
  };
  addAndMakeVisible(editModeBtn);

  previewModeBtn.setButtonText("Preview");
  previewModeBtn.setColour(juce::TextButton::buttonColourId,
                           juce::Colour(0xff2a3a3a));
  previewModeBtn.setColour(juce::TextButton::textColourOffId,
                           juce::Colour(0xffa0a0a0));
  previewModeBtn.onClick = [this]() {
    previewModeBtn.setColour(juce::TextButton::buttonColourId,
                             juce::Colour(0xff8a3a3a));
    previewModeBtn.setColour(juce::TextButton::textColourOffId,
                             juce::Colours::white);
    editModeBtn.setColour(juce::TextButton::buttonColourId,
                          juce::Colour(0xff2a3a3a));
    editModeBtn.setColour(juce::TextButton::textColourOffId,
                          juce::Colour(0xffa0a0a0));
    if (onLiveModeToggled)
      onLiveModeToggled(true);
  };
  addAndMakeVisible(previewModeBtn);

  playBtn.setButtonText("Play Synth");
  playBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a7a3a));
  playBtn.onClick = [this]() {
    if (onPlayAudio)
      onPlayAudio();
  };
  addAndMakeVisible(playBtn);

  stopBtn.setButtonText("Stop Synth");
  stopBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff8a3a3a));
  stopBtn.onClick = [this]() {
    if (onStopAudio)
      onStopAudio();
  };
  addAndMakeVisible(stopBtn);

  synthWaveSelector.addItem("Sine", 1);
  synthWaveSelector.addItem("Square", 2);
  synthWaveSelector.addItem("Triangle", 3);
  synthWaveSelector.addItem("Saw", 4);
  synthWaveSelector.setSelectedId(1, juce::dontSendNotification);
  synthWaveSelector.setColour(juce::ComboBox::backgroundColourId,
                              juce::Colour(0xff2a3a3a));
  synthWaveSelector.setColour(juce::ComboBox::textColourId,
                              juce::Colour(0xffe0e0e0));
  synthWaveSelector.onChange = [this]() {
    if (onSynthWaveformChanged)
      onSynthWaveformChanged(synthWaveSelector.getSelectedId());
  };
  addAndMakeVisible(synthWaveSelector);

  arpToggle.setButtonText("Arp");
  arpToggle.setColour(juce::ToggleButton::textColourId,
                      juce::Colour(0xffe0e0e0));
  arpToggle.onClick = [this]() {
    if (onArpToggled)
      onArpToggled(arpToggle.getToggleState());
  };
  addAndMakeVisible(arpToggle);

  smartMapLabel.setText("PROFESSIONAL SMART MAPS", juce::dontSendNotification);
  smartMapLabel.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
  smartMapLabel.setColour(juce::Label::textColourId, juce::Colour(0xff7ac0a0));
  smartMapLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(smartMapLabel);

  setupBtn(lofiBtn, "Ultra-LoFi");
  lofiBtn.onClick = [this]() {
    if (onSmartMap)
      onSmartMap("LoFi");
  };
  setupBtn(chaoticBtn, "Chaos Mode");
  chaoticBtn.onClick = [this]() {
    if (onSmartMap)
      onSmartMap("Chaotic");
  };
  setupBtn(ambientBtn, "Cloud Ambient");
  ambientBtn.onClick = [this]() {
    if (onSmartMap)
      onSmartMap("Ambient");
  };

  // DSP status label
  dspStatusLabel.setText("No DSP loaded", juce::dontSendNotification);
  dspStatusLabel.setFont(juce::FontOptions(10.0f));
  dspStatusLabel.setColour(juce::Label::textColourId, juce::Colour(0xffa0a0a0));
  dspStatusLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(dspStatusLabel);

  // Build Plugin button — runs cmake + installs .vst3
  buildPluginBtn.setButtonText("Build & Install Plugin");
  buildPluginBtn.setColour(juce::TextButton::buttonColourId,
                           juce::Colour(0xff2a7a3a));
  buildPluginBtn.setColour(juce::TextButton::textColourOffId,
                           juce::Colour(0xffd0ffd8));
  buildPluginBtn.onClick = [this]() {
    if (onBuildPlugin)
      onBuildPlugin();
  };
  addAndMakeVisible(buildPluginBtn);

  // Build progress bar — hidden initially, shown during cmake build
  buildProgressBar.setColour(juce::ProgressBar::backgroundColourId,
                             juce::Colour(0xff1a2a2a));
  buildProgressBar.setColour(juce::ProgressBar::foregroundColourId,
                             juce::Colour(0xff2a9a4a));
  buildProgressBar.setVisible(false);
  addAndMakeVisible(buildProgressBar);

  buildStatusLabel.setText("", juce::dontSendNotification);
  buildStatusLabel.setFont(juce::FontOptions(10.0f));
  buildStatusLabel.setColour(juce::Label::textColourId,
                             juce::Colour(0xff90d0a0));
  buildStatusLabel.setJustificationType(juce::Justification::centred);
  buildStatusLabel.setVisible(false);
  addAndMakeVisible(buildStatusLabel);

  // Quick Rebuild — skip export, just re-run cmake --build (fast iteration)
  quickRebuildBtn.setButtonText("Quick Rebuild");
  quickRebuildBtn.setColour(juce::TextButton::buttonColourId,
                            juce::Colour(0xff1a4a2a));
  quickRebuildBtn.setColour(juce::TextButton::textColourOffId,
                            juce::Colour(0xff80c090));
  quickRebuildBtn.setTooltip(
      "Re-run cmake --build only (no export). Fast when only DSP changed.");
  quickRebuildBtn.onClick = [this]() {
    if (onQuickRebuild)
      onQuickRebuild();
  };
  addAndMakeVisible(quickRebuildBtn);

  // Align row button
  alignRowBtn.setButtonText("Align Row");
  alignRowBtn.setColour(juce::TextButton::buttonColourId,
                        juce::Colour(0xff4a5a6a));
  alignRowBtn.onClick = [this]() {
    if (onAlignRow)
      onAlignRow();
  };
  addAndMakeVisible(alignRowBtn);

  // Center button
  centerBtn.setButtonText("Center");
  centerBtn.setColour(juce::TextButton::buttonColourId,
                      juce::Colour(0xff5a4a6a));
  centerBtn.onClick = [this]() {
    if (onCenterControl)
      onCenterControl();
  };
  addAndMakeVisible(centerBtn);

  // Move row toggle
  moveRowBtn.setButtonText("Move Row");
  moveRowBtn.setToggleState(true, juce::dontSendNotification); // Default on
  moveRowBtn.setColour(juce::ToggleButton::textColourId,
                       juce::Colour(0xffa0a0a0));
  moveRowBtn.setColour(juce::ToggleButton::tickColourId,
                       juce::Colour(0xff7ac0a0));
  moveRowBtn.onClick = [this]() {
    if (onMoveRowModeChanged)
      onMoveRowModeChanged(moveRowBtn.getToggleState());
  };
  addAndMakeVisible(moveRowBtn);

  // Saved palette slots - user saves their own colors here
  paletteLabel.setText("SAVED STYLES", juce::dontSendNotification);
  paletteLabel.setFont(juce::FontOptions(10.0f).withStyle("Bold"));
  paletteLabel.setColour(juce::Label::textColourId, juce::Colour(0xff7ac0a0));
  addAndMakeVisible(paletteLabel);

  // 4 palette slots - initially empty/default
  palette1Btn.setButtonText("");
  palette1Btn.setColour(juce::TextButton::buttonColourId,
                        juce::Colour(0xff3a3a4a));
  palette1Btn.onClick = [this]() {
    selectedPaletteSlot = 1;
    if (onPaletteSelected)
      onPaletteSelected(savedPalette1[0], savedPalette1[1], savedPalette1[2]);
    repaint();
  };
  addAndMakeVisible(palette1Btn);

  palette2Btn.setButtonText("");
  palette2Btn.setColour(juce::TextButton::buttonColourId,
                        juce::Colour(0xff2a2a2a));
  palette2Btn.onClick = [this]() {
    selectedPaletteSlot = 2;
    if (onPaletteSelected)
      onPaletteSelected(savedPalette2[0], savedPalette2[1], savedPalette2[2]);
    repaint();
  };
  addAndMakeVisible(palette2Btn);

  palette3Btn.setButtonText("");
  palette3Btn.setColour(juce::TextButton::buttonColourId,
                        juce::Colour(0xff2a2a2a));
  palette3Btn.onClick = [this]() {
    selectedPaletteSlot = 3;
    if (onPaletteSelected)
      onPaletteSelected(savedPalette3[0], savedPalette3[1], savedPalette3[2]);
    repaint();
  };
  addAndMakeVisible(palette3Btn);

  palette4Btn.setButtonText("");
  palette4Btn.setColour(juce::TextButton::buttonColourId,
                        juce::Colour(0xff2a2a2a));
  palette4Btn.onClick = [this]() {
    selectedPaletteSlot = 4;
    if (onPaletteSelected)
      onPaletteSelected(savedPalette4[0], savedPalette4[1], savedPalette4[2]);
    repaint();
  };
  addAndMakeVisible(palette4Btn);

  // Spacing control
  spacingLabel.setText("Gap:", juce::dontSendNotification);
  spacingLabel.setColour(juce::Label::textColourId, juce::Colour(0xffa0a0a0));
  addAndMakeVisible(spacingLabel);

  spacingSlider.setRange(0, 100, 1);
  spacingSlider.setValue(30); // Default gap of 30px like image 2
  spacingSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  spacingSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 35, 20);
  spacingSlider.setColour(juce::Slider::backgroundColourId,
                          juce::Colour(0xff2a3a3a));
  spacingSlider.setColour(juce::Slider::trackColourId,
                          juce::Colour(0xff7ac0a0));
  spacingSlider.setColour(juce::Slider::thumbColourId,
                          juce::Colour(0xffe0e0e0));
  addAndMakeVisible(spacingSlider);

  // Knob collection grid
  knobCollectionLabel.setText("KNOBS", juce::dontSendNotification);
  knobCollectionLabel.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
  knobCollectionLabel.setColour(juce::Label::textColourId,
                                juce::Colour(0xff7ac0a0));
  addAndMakeVisible(knobCollectionLabel);

  // Add built-in default knob options
  knobImagePaths.add("__default__");
  knobImagePaths.add("__dark__");
  knobImagePaths.add("__light__");
  knobImagePaths.add("__mint__");

  knobGrid = std::make_unique<KnobGridComponent>(*this);
  knobGridViewport.setViewedComponent(knobGrid.get(), false);
  knobGridViewport.setScrollBarsShown(true, false);
  addAndMakeVisible(knobGridViewport);
  knobGrid->updateSize();
}

// KnobGridComponent implementation
void ToolboxComponent::KnobGridComponent::updateSize() {
  int numKnobs = owner.knobImagePaths.size();
  int numRows = (numKnobs + knobsPerRow - 1) / knobsPerRow;
  setSize(knobsPerRow * knobCellSize, numRows * knobCellSize);
}

void ToolboxComponent::KnobGridComponent::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour((int)0xff1a2a2a));

  int numKnobs = (int)owner.knobImagePaths.size();

  for (int i = 0; i < numKnobs; ++i) {
    int col = i % knobsPerRow;
    int row = i / knobsPerRow;

    juce::Rectangle<float> cellBounds(col * knobCellSize, row * knobCellSize,
                                      knobCellSize, knobCellSize);
    juce::String path = owner.knobImagePaths[(size_t)i];

    // Highlight if selected
    bool isSelected = (path == owner.selectedKnobPath);
    if (isSelected) {
      g.setColour(juce::Colour(0xff4a7a6a));
      g.fillRect(cellBounds);
    }

    // Draw knob preview
    float cx = cellBounds.getCentreX();
    float cy = cellBounds.getCentreY();
    float radius = (knobCellSize - 8) / 2.0f;

    juce::Colour outer, inner, indicator;
    bool drawKnob = true;

    if (path.startsWith("__saved__")) {
      juce::File styleFile(path.substring(9));
      if (auto xml = juce::XmlDocument::parse(styleFile)) {
        outer = juce::Colour(
            (juce::uint32)xml->getIntAttribute("outer", (int)0xff3a3a4a));
        inner = juce::Colour(
            (juce::uint32)xml->getIntAttribute("inner", (int)0xff2a2a3a));
        indicator = juce::Colour(
            (juce::uint32)xml->getIntAttribute("indicator", (int)0xff7ac0a0));
      } else {
        outer = juce::Colour(0xff3a3a4a);
        inner = juce::Colour(0xff2a2a3a);
        indicator = juce::Colour(0xff7ac0a0);
      }
    } else if (path == "__default__") {
      outer = juce::Colour(0xff3a3a4a);
      inner = juce::Colour(0xff2a2a3a);
      indicator = juce::Colour(0xff7ac0a0);
    } else if (path == "__dark__") {
      outer = juce::Colour(0xff1a1a2a);
      inner = juce::Colour(0xff0a0a1a);
      indicator = juce::Colour(0xffff6060);
    } else if (path == "__light__") {
      outer = juce::Colour(0xffc0c0c0);
      inner = juce::Colour(0xffe0e0e0);
      indicator = juce::Colour(0xff404040);
    } else if (path == "__mint__") {
      outer = juce::Colour(0xff2a4a4a);
      inner = juce::Colour(0xff1a3a3a);
      indicator = juce::Colour(0xff7ac0a0);
    } else {
      // Custom image thumbnail
      if (i < owner.knobThumbnails.size()) {
        auto &img = owner.knobThumbnails.getReference(i);
        if (img.isValid()) {
          g.drawImage(img, cellBounds.reduced(4),
                      juce::RectanglePlacement::centred);
        }
      }
      drawKnob = false;
    }

    if (drawKnob) {
      g.setColour(outer);
      g.fillEllipse(cx - radius, cy - radius, radius * 2, radius * 2);
      g.setColour(inner);
      g.fillEllipse(cx - radius * 0.75f, cy - radius * 0.75f, radius * 1.5f,
                    radius * 1.5f);
      g.setColour(indicator);
      g.drawLine(cx, cy, cx, cy - radius * 0.6f, 2.0f);
    }

    // Selection border
    if (isSelected) {
      g.setColour(juce::Colours::white);
      g.drawRect(cellBounds.reduced(2), 2.0f);
    }
  }
}

void ToolboxComponent::KnobGridComponent::mouseDown(const juce::MouseEvent &e) {
  int col = e.x / knobCellSize;
  int row = e.y / knobCellSize;
  int index = row * knobsPerRow + col;

  if (index >= 0 && index < owner.knobImagePaths.size()) {
    owner.selectedKnobPath = owner.knobImagePaths[index];

    // Get colors from the selected knob style and update palette
    juce::String path = owner.knobImagePaths[index];
    juce::Colour outer, inner, indicator;

    if (path.startsWith("__saved__")) {
      juce::File styleFile(path.substring(9));
      if (auto xml = juce::XmlDocument::parse(styleFile)) {
        outer = juce::Colour(
            (juce::uint32)xml->getIntAttribute("outer", (int)0xff3a3a4a));
        inner = juce::Colour(
            (juce::uint32)xml->getIntAttribute("inner", (int)0xff2a2a3a));
        indicator = juce::Colour(
            (juce::uint32)xml->getIntAttribute("indicator", 0xff7ac0a0));
      } else {
        outer = juce::Colour(0xff3a3a4a);
        inner = juce::Colour(0xff2a2a3a);
        indicator = juce::Colour(0xff7ac0a0);
      }
    } else if (path == "__default__") {
      outer = juce::Colour(0xff3a3a4a);
      inner = juce::Colour(0xff2a2a3a);
      indicator = juce::Colour(0xff7ac0a0);
    } else if (path == "__dark__") {
      outer = juce::Colour(0xff1a1a2a);
      inner = juce::Colour(0xff0a0a1a);
      indicator = juce::Colour(0xffff6060);
    } else if (path == "__light__") {
      outer = juce::Colour(0xffc0c0c0);
      inner = juce::Colour(0xffe0e0e0);
      indicator = juce::Colour(0xff404040);
    } else if (path == "__mint__") {
      outer = juce::Colour(0xff2a4a4a);
      inner = juce::Colour(0xff1a3a3a);
      indicator = juce::Colour(0xff7ac0a0);
    } else {
      // Default for custom images
      outer = juce::Colour(0xff3a3a4a);
      inner = juce::Colour(0xff2a2a3a);
      indicator = juce::Colour(0xff7ac0a0);
    }

    // Update the palette with these colors
    if (owner.onPaletteSelected) {
      owner.onPaletteSelected(outer, inner, indicator);
    }

    repaint();
  }
}

void ToolboxComponent::saveCurrentStyle(juce::Colour outer, juce::Colour inner,
                                        juce::Colour indicator) {
  // Save to the next slot
  switch (nextSaveSlot) {
  case 1:
    savedPalette1[0] = outer;
    savedPalette1[1] = inner;
    savedPalette1[2] = indicator;
    break;
  case 2:
    savedPalette2[0] = outer;
    savedPalette2[1] = inner;
    savedPalette2[2] = indicator;
    break;
  case 3:
    savedPalette3[0] = outer;
    savedPalette3[1] = inner;
    savedPalette3[2] = indicator;
    break;
  case 4:
    savedPalette4[0] = outer;
    savedPalette4[1] = inner;
    savedPalette4[2] = indicator;
    break;
  }

  // Select this slot and move to next
  selectedPaletteSlot = nextSaveSlot;
  nextSaveSlot = (nextSaveSlot % 4) + 1;

  repaint();
}

void ToolboxComponent::updateSelectedPalette(juce::Colour outer,
                                             juce::Colour inner,
                                             juce::Colour indicator) {
  // Update the currently selected palette slot with new colors
  switch (selectedPaletteSlot) {
  case 1:
    savedPalette1[0] = outer;
    savedPalette1[1] = inner;
    savedPalette1[2] = indicator;
    break;
  case 2:
    savedPalette2[0] = outer;
    savedPalette2[1] = inner;
    savedPalette2[2] = indicator;
    break;
  case 3:
    savedPalette3[0] = outer;
    savedPalette3[1] = inner;
    savedPalette3[2] = indicator;
    break;
  case 4:
    savedPalette4[0] = outer;
    savedPalette4[1] = inner;
    savedPalette4[2] = indicator;
    break;
  }
  repaint();
  savePalettesToFile(); // Auto-save when palette changes
}

void ToolboxComponent::savePalettesToFile() {
  // Save palettes to app data folder
  juce::File configDir =
      juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
          .getChildFile("VSTDesigner");
  if (!configDir.isDirectory())
    configDir.createDirectory();

  juce::File paletteFile = configDir.getChildFile("palettes.xml");

  juce::XmlElement root("Palettes");

  auto addPalette = [&](const char *name, juce::Colour *palettePtr) {
    auto *elem = root.createNewChildElement(name);
    int c0 = (int)palettePtr[0].getARGB();
    int c1 = (int)palettePtr[1].getARGB();
    int c2 = (int)palettePtr[2].getARGB();
    elem->setAttribute("outer", c0);
    elem->setAttribute("inner", c1);
    elem->setAttribute("indicator", c2);
  };

  addPalette("Palette1", savedPalette1);
  addPalette("Palette2", savedPalette2);
  addPalette("Palette3", savedPalette3);
  addPalette("Palette4", savedPalette4);

  root.setAttribute("selectedSlot", selectedPaletteSlot);

  root.writeTo(paletteFile);
}

void ToolboxComponent::loadPalettesFromFile() {
  juce::File configDir =
      juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
          .getChildFile("VSTDesigner");
  juce::File paletteFile = configDir.getChildFile("palettes.xml");

  if (!paletteFile.existsAsFile())
    return;

  auto xml = juce::XmlDocument::parse(paletteFile);
  if (!xml)
    return;

  auto loadPalette = [&](const char *name, juce::Colour *palettePtr) {
    if (auto *elem = xml->getChildByName(name)) {
      int d0 = (int)palettePtr[0].getARGB();
      int d1 = (int)palettePtr[1].getARGB();
      int d2 = (int)palettePtr[2].getARGB();
      palettePtr[0] =
          juce::Colour((juce::uint32)elem->getIntAttribute("outer", d0));
      palettePtr[1] =
          juce::Colour((juce::uint32)elem->getIntAttribute("inner", d1));
      palettePtr[2] =
          juce::Colour((juce::uint32)elem->getIntAttribute("indicator", d2));
    }
  };

  loadPalette("Palette1", savedPalette1);
  loadPalette("Palette2", savedPalette2);
  loadPalette("Palette3", savedPalette3);
  loadPalette("Palette4", savedPalette4);

  selectedPaletteSlot = xml->getIntAttribute("selectedSlot", 1);

  repaint();
}

void ToolboxComponent::saveKnobStyleToCollection(const juce::String &name,
                                                 juce::Colour outer,
                                                 juce::Colour inner,
                                                 juce::Colour indicator) {
  // Save knob style to app data folder
  juce::File configDir =
      juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
          .getChildFile("VSTDesigner")
          .getChildFile("SavedKnobs");
  if (!configDir.isDirectory())
    configDir.createDirectory();

  // Create unique filename
  juce::String safeName = name.replaceCharacters(" /\\:*?\"<>|", "___________");
  if (safeName.isEmpty())
    safeName = "Knob";

  // Find unique name
  juce::File styleFile = configDir.getChildFile(safeName + ".knobstyle");
  int counter = 1;
  while (styleFile.existsAsFile()) {
    styleFile = configDir.getChildFile(safeName + "_" +
                                       juce::String(counter++) + ".knobstyle");
  }

  // Save as XML
  juce::XmlElement root("KnobStyle");
  root.setAttribute("name", name);
  root.setAttribute("outer", (int)outer.getARGB());
  root.setAttribute("inner", (int)inner.getARGB());
  root.setAttribute("indicator", (int)indicator.getARGB());
  root.writeTo(styleFile);

  // Add to knob list with special prefix
  knobImagePaths.insert(0, "__saved__" + styleFile.getFullPathName());
  knobThumbnails.insert(0, juce::Image()); // Will be drawn programmatically

  if (knobGrid)
    knobGrid->updateSize();
  knobGridViewport.repaint();
}

void ToolboxComponent::loadSavedKnobStyles() {
  juce::File configDir =
      juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
          .getChildFile("VSTDesigner")
          .getChildFile("SavedKnobs");

  if (!configDir.isDirectory())
    return;

  auto styleFiles =
      configDir.findChildFiles(juce::File::findFiles, false, "*.knobstyle");
  for (auto &file : styleFiles) {
    knobImagePaths.insert(0, "__saved__" + file.getFullPathName());
    knobThumbnails.insert(0, juce::Image());
  }

  if (knobGrid)
    knobGrid->updateSize();
  knobGridViewport.repaint();
}

void ToolboxComponent::saveKnobCollectionToFile() {
  juce::File configDir =
      juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
          .getChildFile("VSTDesigner");
  if (!configDir.isDirectory())
    configDir.createDirectory();

  juce::File configFile = configDir.getChildFile("knobcollection.xml");

  juce::XmlElement root("KnobCollection");

  // Save all knob paths (except built-in ones which start with __)
  for (const auto &path : knobImagePaths) {
    if (!path.startsWith("__")) {
      auto *elem = root.createNewChildElement("Knob");
      elem->setAttribute("path", path);
    }
  }

  root.writeTo(configFile);
}

void ToolboxComponent::loadKnobCollectionFromFile() {
  juce::File configFile =
      juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
          .getChildFile("VSTDesigner")
          .getChildFile("knobcollection.xml");

  if (!configFile.existsAsFile())
    return;

  auto xml = juce::XmlDocument::parse(configFile);
  if (!xml || xml->getTagName() != "KnobCollection")
    return;

  // Load custom knob paths (add after built-in ones)
  for (auto *elem : xml->getChildIterator()) {
    if (elem->getTagName() == "Knob") {
      juce::String path = elem->getStringAttribute("path");
      if (path.isNotEmpty() && !knobImagePaths.contains(path)) {
        // Check if file still exists
        if (juce::File(path).existsAsFile()) {
          knobImagePaths.add(path);

          // Create thumbnail
          auto img = juce::ImageFileFormat::loadFrom(juce::File(path));
          if (img.isValid()) {
            knobThumbnails.add(
                img.rescaled(40, 40, juce::Graphics::highResamplingQuality));
          } else {
            knobThumbnails.add(juce::Image());
          }
        }
      }
    }
  }

  if (knobGrid)
    knobGrid->updateSize();
  knobGridViewport.repaint();
}

void ToolboxComponent::loadKnobsFromFolder(const juce::File &folder) {
  if (!folder.isDirectory())
    return;

  knobImagePaths.clear();
  knobThumbnails.clear();

  auto pngFiles = folder.findChildFiles(juce::File::findFiles, false, "*.png");
  for (auto &file : pngFiles) {
    knobImagePaths.add(file.getFullPathName());

    // Create thumbnail
    auto img = juce::ImageFileFormat::loadFrom(file);
    if (img.isValid()) {
      knobThumbnails.add(
          img.rescaled(40, 40, juce::Graphics::highResamplingQuality));
    } else {
      knobThumbnails.add(juce::Image());
    }
  }

  if (knobGrid)
    knobGrid->updateSize();
  knobGridViewport.repaint();

  // Save the collection
  saveKnobCollectionToFile();
}

void ToolboxComponent::updateKnobList(const juce::StringArray &paths) {
  knobImagePaths = paths;
  knobThumbnails.clear();

  for (const auto &path : paths) {
    juce::File file(path);
    auto img = juce::ImageFileFormat::loadFrom(file);
    if (img.isValid()) {
      knobThumbnails.add(
          img.rescaled(40, 40, juce::Graphics::highResamplingQuality));
    } else {
      knobThumbnails.add(juce::Image());
    }
  }

  if (knobGrid)
    knobGrid->updateSize();
  knobGridViewport.repaint();
}

void ToolboxComponent::setDSPStatus(bool loaded, const juce::String &filename) {
  dspLoaded = loaded;
  if (loaded) {
    juce::String shortName =
        filename.isNotEmpty()
            ? juce::File(filename).getFileNameWithoutExtension()
            : "Custom";
    dspStatusLabel.setText(
        juce::String(juce::CharPointer_UTF8("\xe2\x9c\x85 ")) + shortName,
        juce::dontSendNotification);
    dspStatusLabel.setColour(juce::Label::textColourId,
                             juce::Colour(0xff7ad090));
    loadDSPBtn.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff2a5a3a));
  } else {
    dspStatusLabel.setText("No DSP loaded", juce::dontSendNotification);
    dspStatusLabel.setColour(juce::Label::textColourId,
                             juce::Colour(0xffa0a0a0));
    loadDSPBtn.setColour(juce::TextButton::buttonColourId,
                         juce::Colour(0xff3a6a8a));
  }
  repaint();
}

void ToolboxComponent::setBuildProgress(double progress,
                                        const juce::String &statusText) {
  buildProgress = progress;
  buildStatusLabel.setText(statusText, juce::dontSendNotification);

  bool show = (progress >= 0.0);
  buildProgressBar.setVisible(show);
  buildStatusLabel.setVisible(show || statusText.isNotEmpty());

  // Colour the bar green on success (1.0), red on error (-2)
  if (progress >= 1.0) {
    buildProgressBar.setColour(juce::ProgressBar::foregroundColourId,
                               juce::Colour(0xff2a9a4a));
    buildStatusLabel.setColour(juce::Label::textColourId,
                               juce::Colour(0xff60e080));
  } else if (progress < -1.0) {
    // Error state: show red bar at 100%
    buildProgress = 1.0;
    buildProgressBar.setColour(juce::ProgressBar::foregroundColourId,
                               juce::Colour(0xff9a2a2a));
    buildStatusLabel.setColour(juce::Label::textColourId,
                               juce::Colour(0xffe07060));
    buildProgressBar.setVisible(true);
    buildStatusLabel.setVisible(true);
  } else {
    buildProgressBar.setColour(juce::ProgressBar::foregroundColourId,
                               juce::Colour(0xff2a9a4a));
    buildStatusLabel.setColour(juce::Label::textColourId,
                               juce::Colour(0xff90d0a0));
  }

  buildInProgress = (progress >= 0.0 && progress < 1.0);
  // Disable the build button while building
  buildPluginBtn.setEnabled(!buildInProgress);
  repaint();
}

void ToolboxComponent::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(0xff1a2a2a));

  // Section dividers
  g.setColour(juce::Colour(0xff3a4a4a));
  g.drawHorizontalLine(45, 10, getWidth() - 10);
  g.drawHorizontalLine(235, 10, getWidth() - 10);
}

void ToolboxComponent::paintOverChildren(juce::Graphics &g) {
  // Draw color swatches on palette buttons - 3 horizontal bars showing
  // Outer/Inner/Line colors
  auto drawPaletteSwatch = [&](juce::TextButton &btn, juce::Colour *palette,
                               bool selected) {
    auto bounds = btn.getBounds().toFloat().reduced(3);
    float barH = bounds.getHeight() / 3.0f;

    // White outline if selected
    if (selected) {
      g.setColour(juce::Colours::white);
      g.drawRoundedRectangle(bounds.expanded(2), 4.0f, 2.0f);
    }

    // Three color bars: Outer, Inner, Line/Accent
    g.setColour(palette[0]); // Outer
    g.fillRoundedRectangle(bounds.getX(), bounds.getY(), bounds.getWidth(),
                           barH - 1, 2.0f);

    g.setColour(palette[1]); // Inner
    g.fillRect(bounds.getX(), bounds.getY() + barH, bounds.getWidth(),
               barH - 1);

    g.setColour(palette[2]); // Line/Accent
    g.fillRoundedRectangle(bounds.getX(), bounds.getY() + barH * 2,
                           bounds.getWidth(), barH, 2.0f);
  };

  drawPaletteSwatch(palette1Btn, savedPalette1, selectedPaletteSlot == 1);
  drawPaletteSwatch(palette2Btn, savedPalette2, selectedPaletteSlot == 2);
  drawPaletteSwatch(palette3Btn, savedPalette3, selectedPaletteSlot == 3);
  drawPaletteSwatch(palette4Btn, savedPalette4, selectedPaletteSlot == 4);
}

void ToolboxComponent::resized() {
  auto area = getLocalBounds().reduced(8);

  int btnH = 24;
  int gap = 4;
  int colW = (area.getWidth() - gap) / 2;

  // Mode selection row
  auto modeRow = area.removeFromTop(btnH + 8);
  editModeBtn.setBounds(modeRow.removeFromLeft(colW));
  modeRow.removeFromLeft(gap);
  previewModeBtn.setBounds(modeRow);
  area.removeFromTop(gap);

  // === 1. BACKGROUND (First thing - set up your canvas) ===
  loadBgBtn.setBounds(area.removeFromTop(btnH + 4));
  loadBgBtn.setColour(juce::TextButton::buttonColourId,
                      juce::Colour(0xff3a5a5a));
  area.removeFromTop(gap);

  // Undo/Redo row
  auto undoRow = area.removeFromTop(btnH);
  undoBtn.setBounds(undoRow.removeFromLeft(colW));
  undoRow.removeFromLeft(gap);
  redoBtn.setBounds(undoRow);
  area.removeFromTop(gap);

  // Zoom row
  auto zoomRow = area.removeFromTop(btnH);
  zoomLabel.setBounds(zoomRow.removeFromLeft(40));
  zoomSelector.setBounds(zoomRow);
  area.removeFromTop(8);

  // === 2. KNOBS (Select your knob style) ===
  knobCollectionLabel.setBounds(area.removeFromTop(16));
  area.removeFromTop(2);
  knobGridViewport.setBounds(
      area.removeFromTop(100)); // Fixed height for knob grid
  knobGrid->updateSize();
  area.removeFromTop(gap);
  loadKnobFolderBtn.setBounds(area.removeFromTop(btnH));
  area.removeFromTop(8);

  // === 3. ADD CONTROLS ===
  titleLabel.setBounds(area.removeFromTop(16));
  titleLabel.setText("ADD CONTROLS", juce::dontSendNotification);
  area.removeFromTop(4);

  // Main buttons - Knob, Slider, Toggle (round), Button (text)
  knobBtn.setBounds(area.removeFromTop(btnH + 4));
  knobBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3a5a4a));
  area.removeFromTop(gap);

  // Slider buttons side by side - H and V
  auto sliderRow = area.removeFromTop(btnH + 4);
  hSliderBtn.setBounds(sliderRow.removeFromLeft(colW));
  hSliderBtn.setButtonText("H-Slider");
  hSliderBtn.setColour(juce::TextButton::buttonColourId,
                       juce::Colour(0xff3a4a5a));
  hSliderBtn.setVisible(true);
  sliderRow.removeFromLeft(gap);
  vSliderBtn.setBounds(sliderRow);
  vSliderBtn.setButtonText("V-Slider");
  vSliderBtn.setColour(juce::TextButton::buttonColourId,
                       juce::Colour(0xff4a3a5a));
  vSliderBtn.setVisible(true);
  area.removeFromTop(gap);

  // Two button types side by side
  auto btnRow = area.removeFromTop(btnH + 4);
  toggleBtn.setBounds(btnRow.removeFromLeft(colW));
  toggleBtn.setButtonText("Round Btn");
  toggleBtn.setColour(juce::TextButton::buttonColourId,
                      juce::Colour(0xff4a3a5a));
  toggleBtn.setVisible(true);
  btnRow.removeFromLeft(gap);
  textBtn.setBounds(btnRow);
  textBtn.setButtonText("Text Btn");
  textBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff5a4a3a));
  textBtn.setVisible(true);
  area.removeFromTop(gap);

  // Clear button
  // LOFIVERB template — full-width, starred button
  lofiverbBtn.setBounds(area.removeFromTop(btnH + 4));
  area.removeFromTop(gap);

  clearBtn.setBounds(area.removeFromTop(btnH));
  area.removeFromTop(8);

  // Hide unused buttons
  rowsLabel.setVisible(false);
  row1Btn.setVisible(false);
  row2Btn.setVisible(false);
  row4Btn.setVisible(false);
  row6Btn.setVisible(false);
  sliderRow1Btn.setVisible(false);
  sliderRow2Btn.setVisible(false);
  randomBtn.setVisible(false);
  labelBtn.setVisible(false);
  area.removeFromTop(gap);

  // Spacing slider
  auto spacingRow = area.removeFromTop(btnH);
  spacingLabel.setBounds(spacingRow.removeFromLeft(30));
  spacingSlider.setBounds(spacingRow);
  area.removeFromTop(gap);

  auto alignRow = area.removeFromTop(btnH);
  alignRowBtn.setBounds(alignRow.removeFromLeft(colW));
  alignRow.removeFromLeft(gap);
  centerBtn.setBounds(alignRow);
  area.removeFromTop(gap);
  moveRowBtn.setBounds(area.removeFromTop(btnH));
  area.removeFromTop(8);

  // Saved styles as mini knobs
  paletteLabel.setBounds(area.removeFromTop(14));
  area.removeFromTop(4);
  auto paletteRow = area.removeFromTop(36); // Taller for knob circles
  int knobSize = 32;
  int spacing = (paletteRow.getWidth() - knobSize * 4) / 5;
  paletteRow.removeFromLeft(spacing);
  palette1Btn.setBounds(
      paletteRow.removeFromLeft(knobSize).withHeight(knobSize));
  paletteRow.removeFromLeft(spacing);
  palette2Btn.setBounds(
      paletteRow.removeFromLeft(knobSize).withHeight(knobSize));
  paletteRow.removeFromLeft(spacing);
  palette3Btn.setBounds(
      paletteRow.removeFromLeft(knobSize).withHeight(knobSize));
  paletteRow.removeFromLeft(spacing);
  palette4Btn.setBounds(
      paletteRow.removeFromLeft(knobSize).withHeight(knobSize));
  area.removeFromTop(8);

  // === 4.5 AUDIO PLAYER ===
  area.removeFromTop(gap);
  audioSectionLabel.setBounds(area.removeFromTop(16));
  area.removeFromTop(4);

  auto audioRow1 = area.removeFromTop(btnH + 4);
  playBtn.setBounds(audioRow1.removeFromLeft(colW));
  audioRow1.removeFromLeft(gap);
  stopBtn.setBounds(audioRow1);
  area.removeFromTop(gap);

  auto audioRow2 = area.removeFromTop(btnH + 4);
  synthWaveSelector.setBounds(audioRow2.removeFromLeft(colW));
  audioRow2.removeFromLeft(gap);
  arpToggle.setBounds(audioRow2);
  area.removeFromTop(gap);

  smartMapLabel.setBounds(area.removeFromTop(16));
  area.removeFromTop(4);
  auto smartRow = area.removeFromTop(btnH);
  int tagW = (smartRow.getWidth() - 2 * gap) / 3;
  lofiBtn.setBounds(smartRow.removeFromLeft(tagW));
  smartRow.removeFromLeft(gap);
  chaoticBtn.setBounds(smartRow.removeFromLeft(tagW));
  smartRow.removeFromLeft(gap);
  ambientBtn.setBounds(smartRow);
  area.removeFromTop(12);

  // === 5. FILE OPERATIONS (Save/Load/Export) ===
  auto fileRow1 = area.removeFromTop(btnH);
  saveBtn.setBounds(fileRow1.removeFromLeft(colW));
  fileRow1.removeFromLeft(gap);
  loadBtn.setBounds(fileRow1);
  area.removeFromTop(gap + 4);
  presetMenuBtn.setBounds(area.removeFromTop(btnH + 4));
  area.removeFromTop(gap);
  area.removeFromTop(gap);
  exportToPluginBtn.setBounds(area.removeFromTop(btnH + 4));
  area.removeFromTop(2);
  dspStatusLabel.setBounds(area.removeFromTop(14));
  area.removeFromTop(gap);
  buildPluginBtn.setBounds(area.removeFromTop(btnH + 8));
  area.removeFromTop(4);

  // Progress bar (visible only during build)
  buildProgressBar.setBounds(area.removeFromTop(14));
  area.removeFromTop(2);
  buildStatusLabel.setBounds(area.removeFromTop(13));
}
