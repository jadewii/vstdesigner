#include "MainComponent.h"

MainComponent::MainComponent() : canvas(projectData) {
  setSize(1400, 900);

  // Initialize preset manager
  presetManager = std::make_unique<PresetManager>(projectData.pluginName);

  setAudioChannels(0, 2);

  // Setup toolbox
  toolbox.onControlSelected = [this](ControlType type) {
    // Smart placement - use click position if set, otherwise place next to last
    // control
    juce::Point<int> placePos(100, 100);
    auto visibleArea = canvasViewport.getViewArea();

    int spacing = toolbox.getSpacing();
    int defaultW = 80, defaultH = 100;

    switch (type) {
    case ControlType::Knob:
      defaultW = 70;
      defaultH = 90;
      break;
    case ControlType::HorizontalSlider:
      defaultW = 150;
      defaultH = 40;
      break;
    case ControlType::VerticalSlider:
      defaultW = 40;
      defaultH = 120;
      break;
    case ControlType::ToggleButton:
      defaultW = 40;
      defaultH = 40;
      break; // Small square for round button
    case ControlType::TextButton:
      defaultW = 100;
      defaultH = 35;
      break;
    case ControlType::Label:
      defaultW = 80;
      defaultH = 25;
      break;
    case ControlType::PresetMenu:
      defaultW = 200;
      defaultH = 30;
      break;
    }

    // Find the LAST ADDED control of this type (for copying style later)
    DraggableControl *lastOfType = nullptr;
    for (int i = canvas.getNumControls() - 1; i >= 0; --i) {
      auto *ctrl = canvas.getControlAt(i);
      if (ctrl && ctrl->getData().type == type) {
        lastOfType = ctrl;
        break;
      }
    }

    // Check if user clicked on canvas to specify placement position
    if (canvas.lastClickPosition.x >= 0 && canvas.lastClickPosition.y >= 0) {
      // Use the clicked position
      placePos = canvas.lastClickPosition;
      canvas.lastClickPosition = {-1, -1}; // Reset after use
    } else {
      if (lastOfType) {
        auto bounds = lastOfType->getBounds();
        int useW = bounds.getWidth();
        int useH = bounds.getHeight();

        placePos.x = bounds.getRight() + spacing + useW / 2;
        placePos.y = bounds.getY() + useH / 2;

        if (placePos.x + useW / 2 > projectData.canvasWidth - 20) {
          placePos.x = bounds.getX() + useW / 2;
          placePos.y = bounds.getBottom() + spacing + useH / 2;
        }

        auto newBounds = juce::Rectangle<int>(
            placePos.x - useW / 2, placePos.y - useH / 2, useW, useH);
        bool collision = true;
        int attempts = 0;
        while (collision && attempts < 20) {
          collision = false;
          for (int i = 0; i < canvas.getNumControls(); ++i) {
            auto *ctrl = canvas.getControlAt(i);
            if (ctrl && ctrl->getBounds().intersects(newBounds)) {
              collision = true;
              placePos.x += useW + spacing;
              if (placePos.x + useW / 2 > projectData.canvasWidth - 20) {
                placePos.x = 50 + useW / 2;
                placePos.y += useH + spacing;
              }
              newBounds = juce::Rectangle<int>(
                  placePos.x - useW / 2, placePos.y - useH / 2, useW, useH);
              break;
            }
          }
          attempts++;
        }
      } else {
        placePos = visibleArea.getCentre();

        auto newBounds =
            juce::Rectangle<int>(placePos.x - defaultW / 2,
                                 placePos.y - defaultH / 2, defaultW, defaultH);
        bool collision = true;
        int attempts = 0;
        while (collision && attempts < 20) {
          collision = false;
          for (int i = 0; i < canvas.getNumControls(); ++i) {
            auto *ctrl = canvas.getControlAt(i);
            if (ctrl && ctrl->getBounds().intersects(newBounds)) {
              collision = true;
              placePos.x += defaultW + spacing;
              if (placePos.x + defaultW / 2 > projectData.canvasWidth - 20) {
                placePos.x = 50 + defaultW / 2;
                placePos.y += defaultH + spacing;
              }
              newBounds = juce::Rectangle<int>(placePos.x - defaultW / 2,
                                               placePos.y - defaultH / 2,
                                               defaultW, defaultH);
              break;
            }
          }
          attempts++;
        }
      }
    } // end of else block for click position check

    // Record snapshot BEFORE adding/modifying anything
    recordSnapshot();

    canvas.addControl(type, placePos);

    // ALWAYS apply current palette colors to new controls
    if (auto *ctrl = canvas.getSelectedControl()) {
      auto &data = ctrl->getData();

      // Always use current palette - this is the global color scheme
      data.knobOuterColour = palettePrimary;
      data.knobInnerColour = paletteSecondary;
      data.knobIndicatorColour = paletteAccent;

      // For buttons, also set ON colors (brighter version)
      if (type == ControlType::ToggleButton ||
          type == ControlType::TextButton) {
        data.onOuterColour = paletteAccent;
        data.onInnerColour = paletteSecondary.brighter(0.3f);
        data.onIndicatorColour = paletteAccent.brighter(0.5f);
      }

      // Copy size and style from last control of same type (if exists)
      if (lastOfType) {
        int lastW = lastOfType->getData().bounds.getWidth();
        int lastH = lastOfType->getData().bounds.getHeight();

        // Find the FIRST (leftmost) control of this type in the same row to get
        // the Y position
        int rowY = lastOfType->getBounds().getY();
        int tolerance = 25;
        for (int i = 0; i < canvas.getNumControls(); ++i) {
          auto *c = canvas.getControlAt(i);
          if (c && c->getData().type == type) {
            if (std::abs(c->getBounds().getY() - rowY) < tolerance) {
              // Use the Y of the first control we find in this row
              rowY = c->getBounds().getY();
              break;
            }
          }
        }

        // Update both size AND position (aligned with first control in row)
        int newX = lastOfType->getBounds().getRight() + spacing;
        int newY = rowY; // Snap to first control's Y position

        // Wrap to the next line if it goes off screen
        if (newX + lastW > projectData.canvasWidth - 10) {
          newX = 50;
          newY += lastH + spacing;
        }

        data.bounds = juce::Rectangle<int>(newX, newY, lastW, lastH);
        ctrl->setBounds(newX, newY, lastW, lastH);

        // Copy style settings
        data.thumbStyle = lastOfType->getData().thumbStyle;
        data.buttonShape = lastOfType->getData().buttonShape;
      }
      ctrl->repaint();

      // Select the newly added control so the next click adds one to its right
      canvas.selectControl(ctrl);
    }
  };

  toolbox.onLoadBackground = [this]() { loadBackgroundImage(); };
  toolbox.onLoadKnobFolder = [this]() { loadKnobFolder(); };
  toolbox.onZoomChanged = [this](int zoom) { setZoom(zoom); };
  toolbox.onSaveProject = [this]() { saveProject(); };
  toolbox.onLoadProject = [this]() { loadProject(); };
  toolbox.onApplyTemplate = [this](const juce::String &templateName) {
    applyTemplate(templateName);
  };
  toolbox.onSmartMap = [this](const juce::String &tag) {
    applySmartMapping(tag);
  };

  // Audio preview callbacks
  toolbox.onPlayAudio = [this]() {
    std::cout << "MainComponent: Play Synth button clicked" << std::endl;
    isPlayingSynth = true;
    referenceSynth.setPlaying(true);
  };
  toolbox.onStopAudio = [this]() {
    std::cout << "MainComponent: Stop Synth button clicked" << std::endl;
    isPlayingSynth = false;
    referenceSynth.setPlaying(false);
  };
  toolbox.onSynthWaveformChanged = [this](int waveformId) {
    referenceSynth.setWaveform((ReferenceSynth::Waveform)(waveformId - 1));
  };
  toolbox.onArpToggled = [this](bool isOn) {
    referenceSynth.setArpEnabled(isOn);
  };
  toolbox.onLiveModeToggled = [this](bool isLive) {
    canvas.setEditMode(!isLive);
    if (isLive) {
      // Clear selection property panel
      propertyPanel.setSelectedControl(nullptr);
    }
  };

  toolbox.onExportToPlugin = [this]() { exportToPlugin(); };
  toolbox.onUndo = [this]() { undo(); };
  toolbox.onRedo = []() { /* redo removed */ };
  toolbox.onDesignPresetMenu = [this]() {
    canvas.addControl(ControlType::PresetMenu,
                      canvasViewport.getViewArea().getCentre());
    // Apply current palette colors to preset menu
    if (auto *ctrl = canvas.getSelectedControl()) {
      auto &data = ctrl->getData();
      data.knobOuterColour = palettePrimary;
      data.knobInnerColour = paletteSecondary;
      data.knobIndicatorColour = paletteAccent;
      data.labelText =
          presetManager->getCurrentPresetName(); // Set initial preset name
      ctrl->repaint();

      // Setup preset callbacks
      setupPresetCallbacks(ctrl);
    }
  };
  toolbox.onApplyTemplate = [this](const juce::String &name) {
    applyTemplate(name);
  };
  toolbox.onAlignRow = [this]() { canvas.alignSelectedRow(); };
  toolbox.onCenterControl = [this]() { canvas.centerSelectedControl(); };
  toolbox.onMoveRowModeChanged = [this](bool moveRow) {
    canvas.moveRowMode = moveRow;
  };
  toolbox.onPaletteSelected = [this](juce::Colour primary,
                                     juce::Colour secondary,
                                     juce::Colour accent) {
    palettePrimary = primary;
    paletteSecondary = secondary;
    paletteAccent = accent;
  };

  toolboxViewport.setViewedComponent(&toolbox, false);
  toolboxViewport.setScrollBarsShown(
      true, false, true, false); // Vertical shown, horizontal hidden
  addAndMakeVisible(toolboxViewport);

  // Setup canvas viewport
  canvasViewport.setViewedComponent(&canvas, false);
  canvasViewport.setScrollBarsShown(true, true);
  addAndMakeVisible(canvasViewport);

  // Setup property panel
  propertyPanel.setProjectData(&projectData);
  propertyPanel.onPaletteChanged = [this](juce::Colour primary,
                                          juce::Colour secondary,
                                          juce::Colour accent) {
    palettePrimary = primary;
    paletteSecondary = secondary;
    paletteAccent = accent;

    // Update the currently selected palette slot with these colors
    toolbox.updateSelectedPalette(primary, secondary, accent);
  };
  propertyPanel.onSaveStyle = [this](juce::Colour outer, juce::Colour inner,
                                     juce::Colour indicator) {
    toolbox.saveCurrentStyle(outer, inner, indicator);
  };
  propertyPanel.onStyleChangedForRow = [this](int style) {
    canvas.applyStyleToRow(style);
  };
  propertyPanel.onPropertyChanged = [this]() {
    canvas.setSize(projectData.canvasWidth, projectData.canvasHeight);
    canvas.repaint();
  };
  propertyPanel.onSaveKnobToCollection =
      [this](const juce::String &name, juce::Colour outer, juce::Colour inner,
             juce::Colour indicator) {
        toolbox.saveKnobStyleToCollection(name, outer, inner, indicator);
      };
  propertyPanel.onCopyColorToNewControls =
      [this](juce::Colour outer, juce::Colour inner, juce::Colour indicator) {
        // Set palette colors so new controls use these colors
        palettePrimary = outer;
        paletteSecondary = inner;
        paletteAccent = indicator;
        // Also update the toolbox palette
        toolbox.updateSelectedPalette(outer, inner, indicator);
      };
  addAndMakeVisible(propertyPanel);

  // Connect canvas selection to property panel - also apply current palette if
  // control clicked
  canvas.onControlSelected = [this](DraggableControl *ctrl) {
    if (ctrl) {
      // Record snapshot BEFORE changing color of existing control
      recordSnapshot();

      // Apply current palette colors to the selected control
      auto &data = ctrl->getData();
      data.knobOuterColour = palettePrimary;
      data.knobInnerColour = paletteSecondary;
      data.knobIndicatorColour = paletteAccent;

      if (data.type == ControlType::ToggleButton ||
          data.type == ControlType::TextButton) {
        data.onOuterColour = paletteAccent;
        data.onInnerColour = paletteSecondary.brighter(0.3f);
        data.onIndicatorColour = paletteAccent.brighter(0.5f);
      }
      ctrl->repaint();

      // Sync to projectData
      ControlData dataCopy = data;
      for (auto &projCtrl : projectData.controls) {
        if (projCtrl.id == dataCopy.id) {
          projCtrl = dataCopy;
          break;
        }
      }
    }
    propertyPanel.setSelectedControl(ctrl);
  };

  // Connect click-to-place callback
  canvas.onPlaceControl = [this](ControlType type, juce::Point<int> pos) {
    canvas.addControl(type, pos);

    // Apply palette colors to new control
    if (auto *ctrl = canvas.getSelectedControl()) {
      auto &data = ctrl->getData();
      data.knobOuterColour = palettePrimary;
      data.knobInnerColour = paletteSecondary;
      data.knobIndicatorColour = paletteAccent;

      if (type == ControlType::ToggleButton ||
          type == ControlType::TextButton) {
        data.onOuterColour = paletteAccent;
        data.onInnerColour = paletteSecondary.brighter(0.3f);
        data.onIndicatorColour = paletteAccent.brighter(0.5f);
      }
      ctrl->repaint();
    }
  };

  // Wire up Audio Preview Parameter modulation!
  canvas.onLiveValueChanged = [this](DraggableControl *ctrl, float val) {
    if (ctrl) {
      auto &data = ctrl->getData();
      std::cout << "MainComponent: Received live value for "
                << data.id.toStdString() << " ("
                << data.targetDSPModule.toStdString() << " -> "
                << data.targetDSPParam.toStdString() << "): " << val
                << " (playing: " << (int)isPlayingSynth << ")" << std::endl;

      if (isPlayingSynth && data.targetDSPModule.isNotEmpty() &&
          data.targetDSPParam.isNotEmpty()) {
        referenceSynth.setParameterValue(data.targetDSPModule.toStdString(),
                                         data.targetDSPParam.toStdString(),
                                         val);
      }
    }
  };

  // Connect delete button - note: delete doesn't use the simple undo system
  propertyPanel.onDeleteControl = [this]() {
    canvas.deleteSelectedControl();
    propertyPanel.setSelectedControl(nullptr);
  };

  // Add keyboard listener for delete key
  addKeyListener(this);
  setWantsKeyboardFocus(true);

  // Auto-load knobs from standard locations
  autoLoadKnobs();

  // Load saved knob collection
  toolbox.loadKnobCollectionFromFile();

  // Load saved knob styles (custom color knobs)
  toolbox.loadSavedKnobStyles();

  // Auto-load random background from suno covers folder
  autoLoadRandomBackground();

  setAudioChannels(0, 2);
}

MainComponent::~MainComponent() { shutdownAudio(); }

void MainComponent::paint(juce::Graphics &g) {
  g.fillAll(juce::Colour(0xff0f1a1a));
}

void MainComponent::resized() {
  auto area = getLocalBounds();

  // Left toolbox
  toolbox.setSize(180 - toolboxViewport.getVerticalScrollBar().getWidth(),
                  1600);
  toolboxViewport.setBounds(area.removeFromLeft(180));

  // Right property panel
  propertyPanel.setBounds(area.removeFromRight(250));

  // Center canvas viewport
  canvasViewport.setBounds(area.reduced(10));
}

void MainComponent::loadBackgroundImage() {
  auto chooser = std::make_shared<juce::FileChooser>(
      "Select Background Image",
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
      "*.png;*.jpg;*.jpeg");

  chooser->launchAsync(juce::FileBrowserComponent::openMode |
                           juce::FileBrowserComponent::canSelectFiles,
                       [this, chooser](const juce::FileChooser &fc) {
                         auto file = fc.getResult();
                         if (file.existsAsFile()) {
                           canvas.setBackgroundImage(file);
                           // Update base canvas size for zoom calculations
                           baseCanvasWidth = projectData.canvasWidth;
                           baseCanvasHeight = projectData.canvasHeight;
                         }
                       });
}

void MainComponent::loadKnobFolder() {
  auto chooser = std::make_shared<juce::FileChooser>(
      "Select Knob Images Folder",
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory));

  chooser->launchAsync(
      juce::FileBrowserComponent::openMode |
          juce::FileBrowserComponent::canSelectDirectories,
      [this, chooser](const juce::FileChooser &fc) {
        auto folder = fc.getResult();
        if (folder.isDirectory()) {
          // Load knobs into toolbox
          toolbox.loadKnobsFromFolder(folder);

          // Also update project data
          projectData.knobImagePaths.clear();
          auto pngFiles =
              folder.findChildFiles(juce::File::findFiles, false, "*.png");
          for (auto &file : pngFiles) {
            projectData.knobImagePaths.add(file.getFullPathName());
          }
        }
      });
}

void MainComponent::setZoom(int zoomPercent) {
  currentZoom = zoomPercent;
  float scale = (float)zoomPercent / 100.0f;

  // Scale the canvas based on the BASE size (100% size)
  int newW = (int)(baseCanvasWidth * scale);
  int newH = (int)(baseCanvasHeight * scale);
  canvas.setSize(newW, newH);
  canvas.repaint();
}

void MainComponent::saveProject() {
  // Sync control data from canvas components back to projectData
  DBG("saveProject: Before sync, projectData has " +
      juce::String((int)projectData.controls.size()) + " controls");
  canvas.syncControlDataToProject();
  DBG("saveProject: After sync, projectData has " +
      juce::String((int)projectData.controls.size()) + " controls");

  auto chooser = std::make_shared<juce::FileChooser>(
      "Save Project",
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
      "*.vstdesign");

  chooser->launchAsync(
      juce::FileBrowserComponent::saveMode |
          juce::FileBrowserComponent::canSelectFiles,
      [this, chooser](const juce::FileChooser &fc) {
        auto file = fc.getResult();
        if (file != juce::File()) {
          auto saveFile = file.withFileExtension("vstdesign");
          if (projectData.saveToFile(saveFile)) {
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::InfoIcon, "Project Saved",
                "Project saved to:\n" + saveFile.getFullPathName());
          }
        }
      });
}

void MainComponent::loadProject() {
  DBG("loadProject() called");

  auto chooser = std::make_shared<juce::FileChooser>(
      "Load Project",
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
      "*.vstdesign");

  auto flags = juce::FileBrowserComponent::openMode |
               juce::FileBrowserComponent::canSelectFiles;

  chooser->launchAsync(flags, [this, chooser](const juce::FileChooser &fc) {
    auto file = fc.getResult();
    DBG("File chooser returned: " + file.getFullPathName());
    if (file.existsAsFile()) {
      if (projectData.loadFromFile(file)) {
        canvas.refreshFromProject();
        propertyPanel.setProjectData(&projectData);
        DBG("Project loaded successfully");
      } else {
        DBG("Failed to load project");
      }
    }
  });
}

void MainComponent::exportCode() {
  auto chooser = std::make_shared<juce::FileChooser>(
      "Export Complete VST Project To Folder",
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory));

  chooser->launchAsync(
      juce::FileBrowserComponent::openMode |
          juce::FileBrowserComponent::canSelectDirectories,
      [this, chooser](const juce::FileChooser &fc) {
        auto folder = fc.getResult();
        if (folder.isDirectory() || folder.getParentDirectory().isDirectory()) {
          auto targetFolder =
              folder.isDirectory() ? folder : folder.getParentDirectory();

          juce::String pluginName = projectData.pluginName.isEmpty()
                                        ? "MyPlugin"
                                        : projectData.pluginName;

          if (CodeExporter::exportFullProject(projectData, targetFolder)) {
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::InfoIcon, "VST Project Exported!",
                "Complete JUCE project exported to:\n" +
                    targetFolder.getChildFile(pluginName).getFullPathName() +
                    "\n\nTo build:\n1. Clone JUCE into the folder\n2. mkdir "
                    "build && cd build\n3. cmake ..\n4. cmake --build . "
                    "--config Release");
          } else {
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::WarningIcon, "Export Failed",
                "Failed to export project files.");
          }
        }
      });
}

// ── Parse parameter IDs from a DSP .cpp ──────────────────────────────────────
struct DSPParam {
  juce::String id, display;
  bool isBool = false;
};

static juce::Array<DSPParam> parseParamsFromDSPCpp(const juce::String &src) {
  juce::Array<DSPParam> out;
  juce::StringArray seen;
  int i = 0, len = src.length();
  while (i < len) {
    if (src[i] != '"') {
      ++i;
      continue;
    }
    int s1 = i + 1;
    int e1 = src.indexOf(s1, "\"");
    if (e1 <= s1) {
      ++i;
      continue;
    }
    juce::String cand = src.substring(s1, e1);
    bool validId = cand.length() >= 2 && cand.length() <= 40 &&
                   cand.containsOnly("abcdefghijklmnopqrstuvwxyz_0123456789");
    if (!validId) {
      i = e1 + 1;
      continue;
    }
    int j = e1 + 1;
    while (j < len && src[j] == ' ')
      ++j;
    if (j >= len || src[j] != ',') {
      i = e1 + 1;
      continue;
    }
    ++j;
    while (j < len && src[j] == ' ')
      ++j;
    if (j >= len || src[j] != '"') {
      i = e1 + 1;
      continue;
    }
    int s2 = j + 1;
    int e2 = src.indexOf(s2, "\"");
    if (e2 <= s2) {
      i = e1 + 1;
      continue;
    }
    juce::String disp = src.substring(s2, e2);
    if (disp.length() < 1 || disp.length() > 60) {
      i = e1 + 1;
      continue;
    }
    int ls = src.substring(0, i).lastIndexOf("\n");
    juce::String ctx = src.substring(ls < 0 ? 0 : ls, i).trim();
    bool isBool = ctx.endsWith("b(") || ctx.contains("AudioParameterBool");
    if (!seen.contains(cand)) {
      seen.add(cand);
      out.add({cand, disp, isBool});
    }
    i = e2 + 1;
  }
  return out;
}

void MainComponent::loadDSPFiles() {

  auto chooser = std::make_shared<juce::FileChooser>(
      "Select DSP .cpp  \xe2\x80\x94  controls auto-label to match parameters",
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
      "*.cpp");

  chooser->launchAsync(
      juce::FileBrowserComponent::openMode |
          juce::FileBrowserComponent::canSelectFiles,
      [this, chooser](const juce::FileChooser &fc) {
        auto cppFile = fc.getResult();
        if (!cppFile.existsAsFile())
          return;

        // Auto-find matching .h next to the .cpp
        juce::File hFile = cppFile.withFileExtension("h");
        if (!hFile.existsAsFile())
          hFile =
              cppFile.getParentDirectory().getChildFile("PluginProcessor.h");

        projectData.customProcessorCppPath = cppFile.getFullPathName();
        projectData.customProcessorHPath =
            hFile.existsAsFile() ? hFile.getFullPathName() : "";

        // Parse parameters from DSP
        juce::String src = cppFile.loadFileAsString();
        auto params = parseParamsFromDSPCpp(src);

        // Auto-assign to canvas controls in declaration order
        canvas.syncControlDataToProject();
        std::vector<int> floatIdx, boolIdx;
        for (int ci = 0; ci < (int)projectData.controls.size(); ++ci) {
          auto t = projectData.controls[(size_t)ci].type;
          if (t == ControlType::Knob || t == ControlType::HorizontalSlider ||
              t == ControlType::VerticalSlider)
            floatIdx.push_back(ci);
          else if (t == ControlType::ToggleButton)
            boolIdx.push_back(ci);
        }

        int fi = 0, bi = 0, mapped = 0;
        juce::String log;
        for (const auto &p : params) {
          if (p.isBool && bi < (int)boolIdx.size()) {
            auto &c = projectData.controls[(size_t)boolIdx[(size_t)bi++]];
            c.parameterName = p.id;
            c.labelText = p.display;
            log += "TOGGLE: " + p.display + " -> " + p.id + "\n";
            ++mapped;
          } else if (!p.isBool && fi < (int)floatIdx.size()) {
            auto &c = projectData.controls[(size_t)floatIdx[(size_t)fi++]];
            c.parameterName = p.id;
            c.labelText = p.display;
            log += "KNOB:   " + p.display + " -> " + p.id + "\n";
            ++mapped;
          }
        }

        canvas.refreshFromProject();
        propertyPanel.setProjectData(&projectData);

        toolbox.setDSPStatus(true, cppFile.getFileName() + " (" +
                                       juce::String(mapped) + " mapped)");

        juce::String msg = "File: " + cppFile.getFileName() + "\n";
        if (hFile.existsAsFile())
          msg += "Header: " + hFile.getFileName() + "\n";
        if (params.isEmpty()) {
          msg += "\nCould not detect parameters automatically.\n"
                 "Manually label controls to match your parameter IDs.";
        } else {
          msg += "\nMapped " + juce::String(mapped) + " of " +
                 juce::String(params.size()) +
                 " params to canvas controls:\n\n" + log;
        }
        msg += "\nReady - click Build & Install!";

        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon, "DSP Loaded & Mapped!", msg);
      });
}

void MainComponent::buildPlugin() {
  // 1. Export to Desktop/VSTBuilds/<PluginName>
  juce::String name =
      projectData.pluginName.isEmpty() ? "MyPlugin" : projectData.pluginName;
  juce::File buildRoot =
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
          .getChildFile("VSTBuilds");
  buildRoot.createDirectory();

  canvas.syncControlDataToProject();

  // Show initial progress
  toolbox.setBuildProgress(0.05, "Exporting source files...");

  if (!CodeExporter::exportFullProject(projectData, buildRoot)) {
    toolbox.setBuildProgress(-2.0, "Export failed");
    juce::AlertWindow::showMessageBoxAsync(
        juce::MessageBoxIconType::WarningIcon, "Export Failed",
        "Could not write source files to:\n" + buildRoot.getFullPathName());
    return;
  }

  juce::File projectFolder = buildRoot.getChildFile(name);
  juce::File buildFolder = projectFolder.getChildFile("build.noindex");
  buildFolder.createDirectory();

  toolbox.setBuildProgress(0.12, "Cleaning build cache...");

  // Fix stale cmake cache so re-runs don't fail
  juce::File cmakeCache = buildFolder.getChildFile("CMakeCache.txt");
  if (cmakeCache.existsAsFile())
    cmakeCache.deleteFile();

  // 2. Run cmake in background thread with step-by-step progress
  juce::File projFolderCopy = projectFolder;
  juce::File buildFolderCopy = buildFolder;
  juce::String nameCopy = name;
  auto *thisPtr = this;

  std::thread([thisPtr, projFolderCopy, buildFolderCopy, nameCopy]() {
    // Locate cmake — std::system() doesn't inherit the user's PATH
    juce::String cmake = "/opt/homebrew/bin/cmake";
    if (!juce::File(cmake).existsAsFile())
      cmake = "/usr/local/bin/cmake";
    if (!juce::File(cmake).existsAsFile())
      cmake = "/Applications/CMake.app/Contents/bin/cmake";
    if (!juce::File(cmake).existsAsFile())
      cmake = "cmake"; // fallback

    auto run = [](const juce::String &cmd) -> bool {
      return std::system(cmd.toRawUTF8()) == 0;
    };

    juce::String bd = buildFolderCopy.getFullPathName();
    juce::String pd = projFolderCopy.getFullPathName();

    // Step 1: cmake configure
    juce::MessageManager::callAsync([thisPtr]() {
      thisPtr->toolbox.setBuildProgress(0.2, "Configuring cmake...");
    });

    bool ok = run("cd \"" + bd + "\" && \"" + cmake + "\" \"" + pd +
                  "\" -DCMAKE_BUILD_TYPE=Release > build.log 2>&1");

    if (!ok) {
      juce::String logOutput =
          juce::File(bd).getChildFile("build.log").loadFileAsString();
      if (logOutput.length() > 1500)
        logOutput = "..." + logOutput.substring(logOutput.length() - 1500);

      juce::MessageManager::callAsync([thisPtr, nameCopy, logOutput]() {
        thisPtr->toolbox.setBuildProgress(-2.0, "cmake configure failed");
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::WarningIcon, "Configure Failed",
            "cmake configure failed.\nCheck JUCE path: " +
                thisPtr->projectData.jucePath +
                "\n\nSources: ~/Desktop/VSTBuilds/" + nameCopy + "\n\nLog:\n" +
                logOutput);
      });
      return;
    }

    // Step 2: compile
    juce::MessageManager::callAsync([thisPtr]() {
      thisPtr->toolbox.setBuildProgress(0.5, "Compiling plugin...");
    });

    ok = run("cd \"" + bd + "\" && \"" + cmake +
             "\" --build . --config Release -j4 > build.log 2>&1");

    // Find and install .vst3 and .component
    juce::String vst3Path;
    juce::String auPath;
    if (ok) {
      juce::MessageManager::callAsync([thisPtr]() {
        thisPtr->toolbox.setBuildProgress(0.9, "Installing to VST3 folder...");
      });

      juce::File artefacts =
          buildFolderCopy.getChildFile(nameCopy + "_artefacts")
              .getChildFile("Release")
              .getChildFile("VST3")
              .getChildFile(nameCopy + ".vst3");
      if (!artefacts.exists())
        artefacts = buildFolderCopy.getChildFile("VST3").getChildFile(nameCopy +
                                                                      ".vst3");

      if (artefacts.exists()) {
        juce::File dest =
            juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                .getChildFile("Library/Audio/Plug-Ins/VST3/Plugin Corp.")
                .getChildFile(nameCopy + ".vst3");

        // Ensure VST3 directory exists
        dest.getParentDirectory().createDirectory();

        // Remove old plugin if exists to avoid permission/overwrite issues
        if (dest.exists()) {
          dest.deleteRecursively();
        }

        juce::String cpCmd =
            "cp -R \"" + artefacts.getFullPathName() + "\" \"" +
            dest.getParentDirectory().getFullPathName() + "/\"";
        int cpResult = std::system(cpCmd.toRawUTF8());

        if (cpResult == 0 && dest.exists()) {
          vst3Path = dest.getFullPathName();
        } else {
          // Log or handle the failure gracefully
          juce::Logger::writeToLog(
              "Failed to copy VST3 to destination: " + dest.getFullPathName() +
              " (Exit code: " + juce::String(cpResult) + ")");
        }
      }
      // Also find and install .component (Audio Unit)
      juce::File auArtefacts =
          buildFolderCopy.getChildFile(nameCopy + "_artefacts")
              .getChildFile("Release")
              .getChildFile("AU")
              .getChildFile(nameCopy + ".component");
      if (!auArtefacts.exists())
        auArtefacts = buildFolderCopy.getChildFile("AU").getChildFile(
            nameCopy + ".component");

      if (auArtefacts.exists()) {
        juce::File auDest =
            juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                .getChildFile("Library/Audio/Plug-Ins/Components/Plugin Corp.")
                .getChildFile(nameCopy + ".component");

        auDest.getParentDirectory().createDirectory();

        if (auDest.exists()) {
          auDest.deleteRecursively();
        }

        juce::String cpAuCmd =
            "cp -R \"" + auArtefacts.getFullPathName() + "\" \"" +
            auDest.getParentDirectory().getFullPathName() + "/\"";
        int cpAuResult = std::system(cpAuCmd.toRawUTF8());

        if (cpAuResult == 0 && auDest.exists()) {
          auPath = auDest.getFullPathName();
        } else {
          juce::Logger::writeToLog(
              "Failed to copy AU to destination: " + auDest.getFullPathName() +
              " (Exit code: " + juce::String(cpAuResult) + ")");
        }
      }
    }

    // Report back on message thread
    juce::String logOutput;
    if (!ok) {
      logOutput = juce::File(bd).getChildFile("build.log").loadFileAsString();
      if (logOutput.length() > 2000)
        logOutput = "..." + logOutput.substring(logOutput.length() - 2000);
    }

    juce::MessageManager::callAsync([thisPtr, ok, nameCopy, vst3Path, auPath,
                                     logOutput]() {
      if (ok && (vst3Path.isNotEmpty() || auPath.isNotEmpty())) {
        thisPtr->toolbox.setBuildProgress(1.0, "Installed! Rescan in DAW");
        thisPtr->toolbox.setDSPStatus(true, nameCopy + " installed!");
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon, "Plugin Built + Installed!",
            nameCopy + " installed to:\n" + vst3Path + "\n" + auPath +
                "\n\nRescan plugins in your DAW and it will appear.");
      } else if (ok) {
        thisPtr->toolbox.setBuildProgress(1.0, "Built (check build folder)");
        thisPtr->toolbox.setDSPStatus(true, "Built (check build folder)");
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon, "Build Succeeded",
            "Plugin compiled but .vst3 not auto-found.\n"
            "Check: ~/Desktop/VSTBuilds/" +
                nameCopy + "/build.noindex/");
      } else {
        thisPtr->toolbox.setBuildProgress(-2.0, "Build failed - check log");
        thisPtr->toolbox.setDSPStatus(false, "");
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::WarningIcon, "Build Failed",
            "cmake --build failed.\n\n"
            "Sources: ~/Desktop/VSTBuilds/" +
                nameCopy + "\n\nCompiler Output:\n" + logOutput);
      }
    });
  }).detach();
}

void MainComponent::onCanvasClicked(juce::Point<int> position) {
  if (placingControl) {
    canvas.addControl(pendingControlType, position);
    placingControl = false;
  }
}

bool MainComponent::keyPressed(const juce::KeyPress &key, juce::Component *) {
  // Delete or Backspace to remove selected control
  if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) {
    canvas.deleteSelectedControl();
    propertyPanel.setSelectedControl(nullptr);
    return true;
  }

  // Cmd+C to copy
  if (key == juce::KeyPress('c', juce::ModifierKeys::commandModifier, 0)) {
    copySelectedControl();
    return true;
  }

  // Cmd+V to paste
  if (key == juce::KeyPress('v', juce::ModifierKeys::commandModifier, 0)) {
    pasteControl();
    return true;
  }

  return false;
}

void MainComponent::copySelectedControl() {
  if (auto *ctrl = canvas.getSelectedControl()) {
    clipboard = std::make_unique<ControlData>(ctrl->getData());
  }
}

void MainComponent::pasteControl() {
  if (!clipboard)
    return;

  // Create new control with offset position
  ControlData data = *clipboard;
  data.id = projectData.generateControlId();
  data.bounds.translate(20, 20); // Offset so it's visible

  projectData.controls.push_back(data);
  canvas.refreshFromProject();
  canvas.repaint();
}

void MainComponent::clearAllControls() {
  // Clear undo history since we're clearing everything
  projectData.controls.clear();
  canvas.refreshFromProject();
  propertyPanel.setSelectedControl(nullptr);
}

void MainComponent::autoLoadKnobs() {
  // Auto-load knobs from standard location
  juce::File knobsDir =
      juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
          .getChildFile("VSTDesigner")
          .getChildFile("Knobs");

  if (knobsDir.isDirectory()) {
    toolbox.loadKnobsFromFolder(knobsDir);
  }

  // Also check Desktop/knobs as fallback
  juce::File desktopKnobs =
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
          .getChildFile("knobs");
  if (desktopKnobs.isDirectory() && projectData.knobImagePaths.isEmpty()) {
    toolbox.loadKnobsFromFolder(desktopKnobs);
  }
}

void MainComponent::autoLoadRandomBackground() {
  // Look for "suno covers" folder on Desktop
  juce::File coversDir =
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
          .getChildFile("suno covers");

  if (!coversDir.isDirectory()) {
    // Try without space
    coversDir = juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
                    .getChildFile("sunocovers");
  }

  if (coversDir.isDirectory()) {
    // Find all image files
    auto imageFiles = coversDir.findChildFiles(juce::File::findFiles, false,
                                               "*.png;*.jpg;*.jpeg");

    if (imageFiles.size() > 0) {
      // Pick a random one
      juce::Random rng;
      int idx = rng.nextInt(imageFiles.size());
      canvas.setBackgroundImage(imageFiles[idx]);

      // Update base canvas size for zoom
      baseCanvasWidth = projectData.canvasWidth;
      baseCanvasHeight = projectData.canvasHeight;
    }
  }
}

void MainComponent::applyTemplate(const juce::String &templateName) {
  // Handle clear
  if (templateName == "clear") {
    clearAllControls();
    lastPlacedPosition = {-1, -1};
    return;
  }

  // Templates add multiple controls - we'll track them all for undo

  auto visibleArea = canvasViewport.getViewArea();
  int centerX = visibleArea.getCentreX();

  // Calculate Y position - if we have existing controls, place below them
  int placeY;
  if (projectData.controls.empty()) {
    placeY = visibleArea.getCentreY();
  } else {
    // Find the bottom-most control
    int maxBottom = 0;
    for (auto &ctrl : projectData.controls) {
      maxBottom = juce::jmax(maxBottom, ctrl.bounds.getBottom());
    }
    placeY = maxBottom + 30; // 30px gap below last row
  }

  struct ControlInfo {
    ControlType type;
    juce::String label;
    juce::String param;
    int x, y, w, h;
    juce::String dspMod = "None";
    juce::String dspParam = "";
  };
  std::vector<ControlInfo> controls;

  juce::Random rng;
  int knobW = 70, knobH = 90;
  int spacing = 10;

  juce::StringArray knobLabels = {"FREQ",    "RES",   "DRIVE", "TONE", "DEPTH",
                                  "RATE",    "DECAY", "SIZE",  "MIX",  "ATTACK",
                                  "RELEASE", "MORPH", "WARP"};

  // Row presets - add rows of knobs/sliders
  if (templateName == "knobs1" || templateName == "knobs2" ||
      templateName == "knobs4" || templateName == "knobs6") {

    int numKnobs = 1;
    if (templateName == "knobs2")
      numKnobs = 2;
    else if (templateName == "knobs4")
      numKnobs = 4;
    else if (templateName == "knobs6")
      numKnobs = 6;

    int totalW = numKnobs * knobW + (numKnobs - 1) * spacing;
    int startX = centerX - totalW / 2;

    for (int i = 0; i < numKnobs; ++i) {
      juce::String label = knobLabels[i % knobLabels.size()];
      controls.push_back({ControlType::Knob, label, label.toLowerCase(),
                          startX + i * (knobW + spacing), placeY, knobW,
                          knobH});
    }
  } else if (templateName == "sliders1" || templateName == "sliders2") {
    int numSliders = (templateName == "sliders1") ? 1 : 2;
    int sliderW = 35, sliderH = 120;
    int totalW = numSliders * sliderW + (numSliders - 1) * spacing * 2;
    int startX = centerX - totalW / 2;

    juce::StringArray sliderLabels = {"60", "250", "1K", "4K", "8K", "16K"};

    for (int i = 0; i < numSliders; ++i) {
      juce::String label = sliderLabels[i % sliderLabels.size()];
      controls.push_back(
          {ControlType::VerticalSlider, label, "slider" + juce::String(i),
           startX + i * (sliderW + spacing * 2), placeY, sliderW, sliderH});
    }
  } else if (templateName == "random") {
    // Generate random row of knobs
    int numKnobs = 3 + rng.nextInt(5); // 3-7 knobs
    int totalW = numKnobs * knobW + (numKnobs - 1) * spacing;
    int startX = centerX - totalW / 2;

    for (int i = 0; i < numKnobs; ++i) {
      juce::String label = knobLabels[rng.nextInt(knobLabels.size())];
      controls.push_back(
          {ControlType::Knob, label, label.toLowerCase() + juce::String(i),
           startX + i * (knobW + spacing), placeY, knobW, knobH});
    }

  } else if (templateName == "lofiverb") {
    // ── LOFIVERB DSP APPLY ────────────────────────────────────────────────
    // Does NOT clear or reposition anything.
    // Walks existing controls and wires DSP module + param based on label.
    // Case-insensitive partial match so "Tim" matches "Time" etc.

    canvas.syncControlDataToProject();

    // Table of label → DSP module + param
    // Big knobs get the most dramatic/audible effects first
    struct DSPMap {
      const char *lbl;
      const char *mod;
      const char *par;
    };
    DSPMap mappings[] = {
        // ── BIG KNOBS (most dramatic effects) ──────────────────────────────
        {"mix", "Valhalla Plate (Modulated)", "mix"}, // MIX = master reverb wet
        {"decay", "Valhalla Plate (Modulated)",
         "decay"},                                 // Decay = reverb bloom
        {"shimmer", "Chorus / Ensemble", "depth"}, // Shimmer = chorus intensity
        {"dark", "Ultra-Q Filter (2x OS)",
         "freq"}, // Dark = filter sweep (very dramatic)
        {"degrade", "Pro Tape Saturation",
         "drive"}, // Degrade = tape saturation
        // ── SLIDERS (fine-grain controls) ─────────────────────────────────
        {"time", "Analog Delay", "time"},
        {"tone", "Analog Delay", "warm"},
        {"feedback", "Analog Delay", "feed"},
        {"feed", "Analog Delay", "feed"},
        {"predelay", "Valhalla Plate (Modulated)", "pre"},
        {"pre", "Valhalla Plate (Modulated)", "pre"},
        {"size", "Valhalla Plate (Modulated)", "size"},
        {"infinite", "Valhalla Plate (Modulated)", "decay"},
        {"damping", "Valhalla Plate (Modulated)", "damp"},
        {"damp", "Valhalla Plate (Modulated)", "damp"},
        {"output", "Valhalla Plate (Modulated)", "mix"},
        {"mod", "Valhalla Plate (Modulated)", "mod"},
        {"diffusion", "Valhalla Plate (Modulated)",
         "mix"}, // Diffusion → renamed to MIX
        // ── TONE KNOBS ────────────────────────────────────────────────────
        {"bright", "Ultra-Q Filter (2x OS)", "res"},
        {"stereo", "Chorus / Ensemble", "depth"},
        {"width", "Chorus / Ensemble", "depth"},
        {"input", "Valhalla Plate (Modulated)", "mix"},
        {"gain", "Valhalla Plate (Modulated)", "mix"},
        // ── TOGGLES ───────────────────────────────────────────────────────
        {"lush", "Chorus / Ensemble", "mix"},
        {"freeze", "Valhalla Plate (Modulated)", "mod"},
    };

    for (auto &ctrl : projectData.controls) {
      juce::String lbl = ctrl.labelText.toLowerCase().trim();
      for (auto &m : mappings) {
        if (lbl.contains(m.lbl)) {
          ctrl.targetDSPModule = m.mod;
          ctrl.targetDSPParam = m.par;
          break; // first match wins
        }
      }
    }

    canvas.refreshFromProject();
    canvas.repaint();
    return; // skip the normal "create controls" loop below
  }

  // Get selected knob image if any
  juce::String knobPath = toolbox.getSelectedKnobPath();

  for (auto &info : controls) {
    ControlData data;
    data.id = projectData.generateControlId();
    data.type = info.type;
    data.labelText = info.label;
    data.parameterName = info.param;
    data.bounds = juce::Rectangle<int>(info.x, info.y, info.w, info.h);
    data.targetDSPModule = info.dspMod;
    data.targetDSPParam = info.dspParam;
    if (info.type == ControlType::Knob)
      data.knobImagePath = knobPath;

    projectData.controls.push_back(data);
  }

  canvas.refreshFromProject();
  canvas.repaint();

  // Update last placed position to end of row for smart placement
  if (!controls.empty()) {
    auto &last = controls.back();
    lastPlacedPosition = {last.x, last.y};
    lastPlacedType = last.type;
    lastPlacedWidth = last.w;
  }
}

// Simple snapshot-based undo - just save the entire control list
void MainComponent::recordSnapshot() {
  // Sync current state from canvas to projectData first
  canvas.syncControlDataToProject();

  // Make a complete copy of all controls
  undoStack.push_back(projectData.controls);

  // Keep max 20 undo levels
  if (undoStack.size() > 20) {
    undoStack.erase(undoStack.begin());
  }
}

void MainComponent::undo() {
  if (undoStack.empty())
    return;

  // Restore previous snapshot
  projectData.controls = undoStack.back();
  undoStack.pop_back();

  // Refresh canvas from restored data
  canvas.refreshFromProject();
  canvas.repaint();
  propertyPanel.setSelectedControl(nullptr);
}

void MainComponent::exportToPlugin() {
  canvas.syncControlDataToProject();

  auto chooser = std::make_shared<juce::FileChooser>(
      "Export Plugin To Folder",
      juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
          .getChildFile("VSTBuilds")
          .getChildFile(projectData.pluginName.isEmpty()
                            ? "MyPlugin"
                            : projectData.pluginName));

  chooser->launchAsync(
      juce::FileBrowserComponent::openMode |
          juce::FileBrowserComponent::canSelectDirectories,
      [this, chooser](const juce::FileChooser &fc) {
        auto folder = fc.getResult();
        if (!folder.isDirectory()) {
          // Auto-create if it doesn't exist but parent exists
          if (folder.getParentDirectory().isDirectory()) {
            folder.createDirectory();
          } else {
            return;
          }
        }

        statusLabel.setText("Exporting Modular DSP...",
                            juce::dontSendNotification);

        juce::Thread::launch([this, folder]() {
          // Clear any old custom processor paths so we use the template
          // generator
          projectData.customProcessorHPath = juce::String();
          projectData.customProcessorCppPath = juce::String();

          bool ok = CodeExporter::exportFullProject(projectData, folder);

          juce::MessageManager::callAsync([this, ok, folder]() {
            if (ok) {
              toolbox.setDSPStatus(true, "DSP Generated (Modular)");
              statusLabel.setText("Building Plugin...",
                                  juce::dontSendNotification);

              // Immediately kick off the build
              buildPlugin();
            } else {
              juce::AlertWindow::showMessageBoxAsync(
                  juce::MessageBoxIconType::WarningIcon, "Export Failed",
                  "Failed to export project files.");
              statusLabel.setText("Export Failed", juce::dontSendNotification);
            }
          });
        });
      });
}

void MainComponent::buildAndTest() {
  // First export the UI
  exportToPlugin();

  // Build the plugin using a shell script
  juce::File buildScript(
      "/Users/jade/CascadeProjects/ChaoticReverb/build-and-test.sh");
  if (buildScript.existsAsFile()) {
    juce::ChildProcess process;
    process.start("/bin/bash " + buildScript.getFullPathName());
  } else {
    juce::AlertWindow::showMessageBoxAsync(
        juce::AlertWindow::WarningIcon, "Build Script Missing",
        "Create build-and-test.sh in ChaoticReverb folder first.\n"
        "Or run: cd /Users/jade/CascadeProjects/ChaoticReverb/build && cmake "
        "--build . && open *.app");
  }
}

void MainComponent::sendToWorkbench() {
  // Sync control data from canvas components back to projectData
  canvas.syncControlDataToProject();

  // Export project as JSON for DSP Workbench to load
  juce::File workbenchDir("/Users/jade/CascadeProjects/DSPWorkbench");
  juce::File projectFile = workbenchDir.getChildFile("current_project.json");

  // Build JSON with all controls including colors and knob images
  juce::String json = "{\n";
  json << "  \"pluginName\": \"" << projectData.pluginName << "\",\n";
  json << "  \"canvasWidth\": " << projectData.canvasWidth << ",\n";
  json << "  \"canvasHeight\": " << projectData.canvasHeight << ",\n";
  json << "  \"backgroundImagePath\": \"" << projectData.backgroundImagePath
       << "\",\n";
  json << "  \"canvasBackgroundColour\": \""
       << projectData.canvasBackgroundColour.toString() << "\",\n";
  json << "  \"controls\": [\n";

  for (int i = 0; i < (int)projectData.controls.size(); ++i) {
    auto &ctrl = projectData.controls[(size_t)i];
    json << "    {\n";
    json << "      \"id\": \"" << ctrl.id << "\",\n";
    json << "      \"type\": " << (int)ctrl.type << ",\n";
    json << "      \"label\": \"" << ctrl.labelText << "\",\n";
    json << "      \"x\": " << ctrl.bounds.getX() << ",\n";
    json << "      \"y\": " << ctrl.bounds.getY() << ",\n";
    json << "      \"width\": " << ctrl.bounds.getWidth() << ",\n";
    json << "      \"height\": " << ctrl.bounds.getHeight() << ",\n";
    json << "      \"value\": 0.5,\n";
    json << "      \"knobImagePath\": \"" << ctrl.knobImagePath << "\",\n";
    json << "      \"knobOuterColour\": \"" << ctrl.knobOuterColour.toString()
         << "\",\n";
    json << "      \"knobInnerColour\": \"" << ctrl.knobInnerColour.toString()
         << "\",\n";
    json << "      \"knobIndicatorColour\": \""
         << ctrl.knobIndicatorColour.toString() << "\",\n";
    json << "      \"dspTarget\": \"\"\n";
    json << "    }" << (i < (int)projectData.controls.size() - 1 ? "," : "")
         << "\n";
  }

  json << "  ]\n";
  json << "}\n";

  projectFile.replaceWithText(json);

  // Launch DSP Workbench
  juce::File workbenchApp = workbenchDir.getChildFile(
      "build/DSPWorkbench_artefacts/Release/DSP Workbench.app");
  if (workbenchApp.exists()) {
    juce::Process::openDocument(workbenchApp.getFullPathName(), "");
    statusLabel.setText("Sent to DSP Workbench - " +
                            juce::String((int)projectData.controls.size()) +
                            " controls",
                        juce::dontSendNotification);
  } else {
    juce::AlertWindow::showMessageBoxAsync(
        juce::AlertWindow::WarningIcon, "DSP Workbench Not Found",
        "Build DSP Workbench first:\ncd "
        "/Users/jade/CascadeProjects/DSPWorkbench/build && cmake --build .");
  }
}

void MainComponent::setupPresetCallbacks(DraggableControl *presetControl) {
  if (!presetControl || !presetManager)
    return;

  // Next preset (right arrow)
  presetControl->onPresetNext = [this, presetControl]() {
    presetManager->nextPreset();
    presetControl->getData().labelText = presetManager->getCurrentPresetName();
    presetControl->repaint();
  };

  // Previous preset (left arrow)
  presetControl->onPresetPrevious = [this, presetControl]() {
    presetManager->previousPreset();
    presetControl->getData().labelText = presetManager->getCurrentPresetName();
    presetControl->repaint();
  };

  // Toggle favorite (heart icon)
  presetControl->onPresetToggleFavorite = [this, presetControl]() {
    int currentIndex = presetManager->getCurrentPresetIndex();
    presetManager->toggleFavorite(currentIndex);

    // Update visual state - toggle the presetShowFavorites flag
    presetControl->getData().presetShowFavorites =
        presetManager->isFavorite(currentIndex);
    presetControl->repaint();
  };

  // Save preset (save icon)
  presetControl->onPresetSave = [this]() {
    auto *dialog = new juce::AlertWindow(
        "Save Preset", "Enter preset name:", juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor("name", "My Preset", "Preset Name:");
    dialog->addButton("Save", 1);
    dialog->addButton("Cancel", 0);

    dialog->enterModalState(
        true, juce::ModalCallbackFunction::create([this, dialog](int result) {
          if (result == 1) {
            juce::String presetName = dialog->getTextEditorContents("name");

            // For now, save empty parameter map (in real plugin, would save
            // all parameter values)
            std::map<juce::String, float> params;

            if (presetManager->savePreset(presetName, params)) {
              juce::AlertWindow::showMessageBoxAsync(
                  juce::MessageBoxIconType::InfoIcon, "Preset Saved",
                  "Preset '" + presetName + "' saved successfully!");
            }
          }
          delete dialog;
        }),
        true);
  };
}

void MainComponent::prepareToPlay(int samplesPerBlockExpected,
                                  double sampleRate) {
  referenceSynth.prepareToPlay(samplesPerBlockExpected, sampleRate);

  juce::dsp::ProcessSpec spec;
  spec.sampleRate = sampleRate;
  spec.maximumBlockSize = (juce::uint32)samplesPerBlockExpected;
  spec.numChannels = 2; // Stereo output

  reverb.prepare(sampleRate, samplesPerBlockExpected);

  // Digital delay
  delayLine.prepare(spec);
  delayLine.setMaximumDelayInSamples((int)(sampleRate * 2.0));
  delayFeedbackBufferL.assign((size_t)samplesPerBlockExpected, 0.0f);
  delayFeedbackBufferR.assign((size_t)samplesPerBlockExpected, 0.0f);

  // Analog delay (warm)
  analogDelayLine.prepare(spec);
  analogDelayLine.setMaximumDelayInSamples((int)(sampleRate * 2.0));
  analogFbBufL.assign((size_t)samplesPerBlockExpected, 0.0f);
  analogFbBufR.assign((size_t)samplesPerBlockExpected, 0.0f);

  analogDelayLPF.prepare(spec);
  analogDelayLPF.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
  analogDelayLPF.setCutoffFrequency(4000.0f); // warm default

  filter.prepare(spec);

  chorus.prepare(spec);

  phaser.prepare(spec);
  phaser.setRate(0.5f);
  phaser.setDepth(0.7f);
  phaser.setCentreFrequency(1000.0f);
  phaser.setFeedback(0.5f);
  phaser.setMix(0.5f);

  tapeSaturation.prepare(spec);
  tapeLowpass.prepare(spec);
  tapeLowpass.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
  tapeLowpass.setCutoffFrequency(8000.0f);

  compressor.prepare(spec);
  compressor.setThreshold(-12.0f);
  compressor.setRatio(4.0f);
  compressor.setAttack(5.0f);
  compressor.setRelease(100.0f);

  tremoloPhase = 0.0f;
}

void MainComponent::getNextAudioBlock(
    const juce::AudioSourceChannelInfo &bufferToFill) {
  // 0. Reset synth parameters to defaults (so deleted/unassigned controls don't
  // stick)
  referenceSynth.resetParameters();

  // 2. Map current UI control values to DSP parameters
  bool hasReverb = false, hasDelay = false, hasAnalogDelay = false,
       hasFilter = false, hasChorus = false, hasTape = false, hasPhaser = false,
       hasTremolo = false;

  canvas.syncControlDataToProject();

  for (const auto &ctrl : projectData.controls) {
    juce::String mod = ctrl.targetDSPModule.trim().toLowerCase();
    juce::String param = ctrl.targetDSPParam.trim().toLowerCase();

    if (mod.isEmpty() || param.isEmpty())
      continue;

    float normVal = ctrl.liveValue;
    if (ctrl.type == ControlType::ToggleButton)
      normVal = ctrl.liveValue > 0.5f ? 1.0f : 0.0f;

    // ---- Reverb ----
    if (mod.contains("reverb") || mod.contains("valhalla") ||
        mod.contains("plate")) {
      hasReverb = true;
      if (param.contains("mix"))
        reverbParams.wetLevel = normVal;
      else if (param.contains("size") || param.contains("room"))
        reverbParams.roomSize = normVal;
      else if (param.contains("damp"))
        reverbParams.damping = normVal;
      else if (param.contains("decay"))
        reverbParams.width = normVal;
      else if (param.contains("mod"))
        reverbParams.freezeMode = normVal;
      else if (param.contains("pre"))
        reverbPreDelay = normVal;

      // ---- Analog delay (warm, colored repeats) ----
    } else if (mod.contains("analog")) {
      hasAnalogDelay = true;
      if (param.contains("time")) {
        analogDelayTime = normVal;
        analogDelayLine.setDelay((float)(normVal * currentSampleRate * 1.5f));
      } else if (param.contains("feed")) {
        analogDelayFeedback = normVal * 0.85f; // cap to avoid runaway
      } else if (param.contains("mix")) {
        analogDelayMix = normVal;
      } else if (param.contains("warm") || param.contains("tone")) {
        analogDelayWarmth = normVal;
        // Map 0(bright)→12kHz, 1(dark)→800Hz
        float cutoff = 12000.0f * std::pow(800.0f / 12000.0f, normVal);
        analogDelayLPF.setCutoffFrequency(cutoff);
      }

      // ---- Digital delay (clean) ----
    } else if (mod.contains("delay")) {
      hasDelay = true;
      if (param.contains("time")) {
        delayTime = normVal;
        delayLine.setDelay((float)(normVal * currentSampleRate * 1.5f));
      } else if (param.contains("feed")) {
        delayFeedback = normVal * 0.9f;
      } else if (param.contains("mix")) {
        delayMix = normVal;
      }

      // ---- Filter ----
    } else if (mod.contains("filter") || mod.contains("ultra-q")) {
      hasFilter = true;
      if (param.contains("cut") || param.contains("freq")) {
        float freq = 20.0f * std::pow(1000.0f, normVal);
        filter.setCutoffFrequency(freq);
      } else if (param.contains("res")) {
        filter.setResonance(0.1f + normVal * 2.0f);
      }

      // ---- Chorus / Ensemble ----
    } else if (mod.contains("chorus") || mod.contains("ensemble")) {
      hasChorus = true;
      if (param.contains("rate"))
        chorus.setRate(normVal * 10.0f);
      else if (param.contains("depth"))
        chorus.setDepth(normVal);
      else if (param.contains("mix"))
        chorus.setMix(normVal);

      // ---- Phaser ----
    } else if (mod.contains("phaser") || mod.contains("phase")) {
      hasPhaser = true;
      if (param.contains("rate"))
        phaser.setRate(normVal * 5.0f);
      else if (param.contains("depth"))
        phaser.setDepth(normVal);
      else if (param.contains("feed"))
        phaser.setFeedback(normVal * 0.9f);
      else if (param.contains("mix"))
        phaser.setMix(normVal);
      else if (param.contains("freq"))
        phaser.setCentreFrequency(200.0f + normVal * 4000.0f);

      // ---- Tremolo (amplitude LFO) ----
    } else if (mod.contains("tremolo") || mod.contains("trem")) {
      hasTremolo = true;
      if (param.contains("rate"))
        tremoloRate = 0.1f + normVal * 20.0f;
      else if (param.contains("depth"))
        tremoloDepth = normVal;
      else if (param.contains("mix"))
        tremoloMix = normVal;

      // ---- Tape / LoFi saturation ----
    } else if (mod.contains("tape") || mod.contains("lofi") ||
               mod.contains("sat")) {
      hasTape = true;
      if (param.contains("drive") || param.contains("sat"))
        tapeDrive = 1.0f + normVal * 3.0f;
    }

    referenceSynth.setParameterValue(mod.toStdString(), param.toStdString(),
                                     normVal);
  }

  if (hasReverb) {
    reverb.setParameters(reverbParams.roomSize, reverbParams.damping,
                         reverbParams.width, reverbParams.freezeMode,
                         reverbParams.wetLevel, reverbPreDelay * 100.0f);
  }

  // 2. Generate synth audio
  referenceSynth.getNextAudioBlock(bufferToFill);

  // 3. Process audio through FX chain
  auto *buf = bufferToFill.buffer;
  int numSamples = bufferToFill.numSamples;
  int startSample = bufferToFill.startSample;

  juce::dsp::AudioBlock<float> block(*buf, (size_t)startSample);
  juce::dsp::ProcessContextReplacing<float> context(block);

  // Tape saturation first
  if (hasTape) {
    block.multiplyBy(tapeDrive);
    tapeSaturation.process(context);
    tapeLowpass.process(context);
    block.multiplyBy(1.0f / (1.0f + (tapeDrive - 1.0f) * 0.5f));
  }

  // Chorus
  if (hasChorus)
    chorus.process(context);

  // Phaser
  if (hasPhaser)
    phaser.process(context);

  // Filter
  if (hasFilter)
    filter.process(context);

  // Digital delay with feedback
  if (hasDelay) {
    int nCh = buf->getNumChannels();
    for (int i = 0; i < numSamples; ++i) {
      for (int ch = 0; ch < nCh; ++ch) {
        auto &fbBuf = (ch == 0) ? delayFeedbackBufferL : delayFeedbackBufferR;
        float in = buf->getSample(ch, startSample + i);
        float delayed = delayLine.popSample(ch);
        delayLine.pushSample(ch, in + delayed * delayFeedback);
        buf->setSample(ch, startSample + i,
                       in * (1.0f - delayMix) + delayed * delayMix);
        fbBuf[(size_t)i] = delayed;
      }
    }
  }

  // Analog delay with LPF-colored feedback
  if (hasAnalogDelay) {
    int nCh = buf->getNumChannels();
    for (int i = 0; i < numSamples; ++i) {
      for (int ch = 0; ch < nCh; ++ch) {
        float in = buf->getSample(ch, startSample + i);
        float delayed = analogDelayLine.popSample(ch);
        // Warm the feedback through the LPF
        float warmedFb =
            analogDelayLPF.processSample(ch, delayed * analogDelayFeedback);
        analogDelayLine.pushSample(ch, in + warmedFb);
        buf->setSample(ch, startSample + i,
                       in * (1.0f - analogDelayMix) + delayed * analogDelayMix);
      }
    }
  }

  // Reverb
  if (hasReverb)
    reverb.process(context);

  // Tremolo (sample-by-sample LFO amplitude mod)
  if (hasTremolo && tremoloMix > 0.001f) {
    float twoPi = juce::MathConstants<float>::twoPi;
    float phaseInc = tremoloRate / (float)currentSampleRate;
    int nCh = buf->getNumChannels();
    for (int i = 0; i < numSamples; ++i) {
      float lfo =
          1.0f - tremoloDepth * 0.5f * (1.0f + std::sin(twoPi * tremoloPhase));
      float gain = 1.0f - tremoloMix + tremoloMix * lfo;
      for (int ch = 0; ch < nCh; ++ch) {
        float s = buf->getSample(ch, startSample + i);
        buf->setSample(ch, startSample + i, s * gain);
      }
      tremoloPhase += phaseInc;
      if (tremoloPhase >= 1.0f)
        tremoloPhase -= 1.0f;
    }
  }

  // Master compressor
  compressor.process(context);

  // Final output — soft limit instead of hard clip to avoid digital artifacts
  block.multiplyBy(0.7f); // Pull back master volume to safe level
  for (int ch = 0; ch < (int)block.getNumChannels(); ++ch) {
    auto *samples = block.getChannelPointer((size_t)ch);
    for (int i = 0; i < (int)block.getNumSamples(); ++i)
      samples[i] =
          std::tanh(samples[i]); // Soft saturation limiter — no harsh clipping
  }
}

void MainComponent::releaseResources() {
  referenceSynth.releaseResources();
  delayLine.reset();
  analogDelayLine.reset();
  analogDelayLPF.reset();
  reverb.reset();
  filter.reset();
  chorus.reset();
  phaser.reset();
  tapeLowpass.reset();
  tapeSaturation.reset();
}

void MainComponent::applySmartMapping(const juce::String &tag) {
  juce::String t = tag.toLowerCase();
  auto &controls = projectData.controls;

  std::cout << "MainComponent: Applying Smart Mapping for tag: " << tag
            << std::endl;

  for (size_t i = 0; i < controls.size(); ++i) {
    auto &c = controls[i];

    if (t == "lofi") {
      if (i % 3 == 0) {
        c.targetDSPModule = "Ultra-Q Filter (2x OS)";
        c.targetDSPParam = "Cutoff";
      } else if (i % 3 == 1) {
        c.targetDSPModule = "Pro Tape Saturation";
        c.targetDSPParam = "Drive";
      } else {
        c.targetDSPModule = "Pro Tape Saturation";
        c.targetDSPParam = "Wow";
      }
    } else if (t == "chaotic") {
      if (i % 3 == 0) {
        c.targetDSPModule = "Ultra-Q Filter (2x OS)";
        c.targetDSPParam = "Resonance";
      } else if (i % 3 == 1) {
        c.targetDSPModule = "Simple Delay";
        c.targetDSPParam = "Time";
      } else {
        c.targetDSPModule = "Simple Delay";
        c.targetDSPParam = "Mix";
      }
    } else if (t == "ambient") {
      if (i % 3 == 0) {
        c.targetDSPModule = "Valhalla Plate (Modulated)";
        c.targetDSPParam = "Mix";
      } else if (i % 3 == 1) {
        c.targetDSPModule = "Valhalla Plate (Modulated)";
        c.targetDSPParam = "Decay";
      } else {
        c.targetDSPModule = "Ultra-Q Filter (2x OS)";
        c.targetDSPParam = "Cutoff";
      }
    }
  }

  // Refresh GUI to show new assignments
  canvas.repaint();
}
