#include "MainComponent.h"

MainComponent::MainComponent()
    : canvas(projectData) {
    setSize(1400, 900);
    
    // Setup toolbox
    toolbox.onControlSelected = [this](ControlType type) {
        // Smart placement - use click position if set, otherwise place next to last control
        juce::Point<int> placePos;
        auto visibleArea = canvasViewport.getViewArea();
        
        int spacing = toolbox.getSpacing();
        int defaultW = 80, defaultH = 100;
        
        switch (type) {
            case ControlType::Knob: defaultW = 70; defaultH = 90; break;
            case ControlType::HorizontalSlider: defaultW = 150; defaultH = 40; break;
            case ControlType::VerticalSlider: defaultW = 40; defaultH = 120; break;
            case ControlType::ToggleButton: defaultW = 40; defaultH = 40; break;  // Small square for round button
            case ControlType::TextButton: defaultW = 100; defaultH = 35; break;
            case ControlType::Label: defaultW = 80; defaultH = 25; break;
        }
        
        // Find the LAST ADDED control of this type (for copying style later)
        DraggableControl* lastOfType = nullptr;
        for (int i = canvas.getNumControls() - 1; i >= 0; --i) {
            auto* ctrl = canvas.getControlAt(i);
            if (ctrl && ctrl->getData().type == type) {
                lastOfType = ctrl;
                break;
            }
        }
        
        // Check if user clicked on canvas to specify placement position
        if (canvas.lastClickPosition.x >= 0 && canvas.lastClickPosition.y >= 0) {
            // Use the clicked position
            placePos = canvas.lastClickPosition;
            canvas.lastClickPosition = {-1, -1};  // Reset after use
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
                
                auto newBounds = juce::Rectangle<int>(placePos.x - useW/2, placePos.y - useH/2, useW, useH);
                bool collision = true;
                int attempts = 0;
                while (collision && attempts < 20) {
                    collision = false;
                    for (int i = 0; i < canvas.getNumControls(); ++i) {
                        auto* ctrl = canvas.getControlAt(i);
                        if (ctrl && ctrl->getBounds().intersects(newBounds)) {
                            collision = true;
                            placePos.x += useW + spacing;
                            if (placePos.x + useW/2 > projectData.canvasWidth - 20) {
                                placePos.x = 50 + useW/2;
                                placePos.y += useH + spacing;
                            }
                            newBounds = juce::Rectangle<int>(placePos.x - useW/2, placePos.y - useH/2, useW, useH);
                            break;
                        }
                    }
                    attempts++;
                }
            } else {
                placePos = visibleArea.getCentre();
                
                auto newBounds = juce::Rectangle<int>(placePos.x - defaultW/2, placePos.y - defaultH/2, defaultW, defaultH);
                bool collision = true;
                int attempts = 0;
                while (collision && attempts < 20) {
                    collision = false;
                    for (int i = 0; i < canvas.getNumControls(); ++i) {
                        auto* ctrl = canvas.getControlAt(i);
                        if (ctrl && ctrl->getBounds().intersects(newBounds)) {
                            collision = true;
                            placePos.x += defaultW + spacing;
                            if (placePos.x + defaultW/2 > projectData.canvasWidth - 20) {
                                placePos.x = 50 + defaultW/2;
                                placePos.y += defaultH + spacing;
                            }
                            newBounds = juce::Rectangle<int>(placePos.x - defaultW/2, placePos.y - defaultH/2, defaultW, defaultH);
                            break;
                        }
                    }
                    attempts++;
                }
            }
        }  // end of else block for click position check
        
        canvas.addControl(type, placePos);
        
        // ALWAYS apply current palette colors to new controls
        if (auto* ctrl = canvas.getSelectedControl()) {
            auto& data = ctrl->getData();
            
            // Always use current palette - this is the global color scheme
            data.knobOuterColour = palettePrimary;
            data.knobInnerColour = paletteSecondary;
            data.knobIndicatorColour = paletteAccent;
            
            // For buttons, also set ON colors (brighter version)
            if (type == ControlType::ToggleButton || type == ControlType::TextButton) {
                data.onOuterColour = paletteAccent;
                data.onInnerColour = paletteSecondary.brighter(0.3f);
                data.onIndicatorColour = paletteAccent.brighter(0.5f);
            }
            
            // Copy size and style from last control of same type (if exists)
            if (lastOfType) {
                int lastW = lastOfType->getData().bounds.getWidth();
                int lastH = lastOfType->getData().bounds.getHeight();
                
                // Find the FIRST (leftmost) control of this type in the same row to get the Y position
                int rowY = lastOfType->getBounds().getY();
                int tolerance = 25;
                for (int i = 0; i < canvas.getNumControls(); ++i) {
                    auto* ctrl = canvas.getControlAt(i);
                    if (ctrl && ctrl->getData().type == type) {
                        if (std::abs(ctrl->getBounds().getY() - rowY) < tolerance) {
                            // Use the Y of the first control we find in this row
                            rowY = ctrl->getBounds().getY();
                            break;
                        }
                    }
                }
                
                // Update both size AND position (aligned with first control in row)
                int newX = lastOfType->getBounds().getRight() + spacing;
                int newY = rowY;  // Snap to first control's Y position
                
                data.bounds = juce::Rectangle<int>(newX, newY, lastW, lastH);
                ctrl->setBounds(newX, newY, lastW, lastH);
                
                // Copy style settings
                data.thumbStyle = lastOfType->getData().thumbStyle;
                data.buttonShape = lastOfType->getData().buttonShape;
            }
            ctrl->repaint();
        }
    };
    
    toolbox.onLoadBackground = [this]() { loadBackgroundImage(); };
    toolbox.onLoadKnobFolder = [this]() { loadKnobFolder(); };
    toolbox.onZoomChanged = [this](int zoom) { setZoom(zoom); };
    toolbox.onSaveProject = [this]() { saveProject(); };
    toolbox.onLoadProject = [this]() { loadProject(); };
    toolbox.onUndo = [this]() { undo(); };
    toolbox.onRedo = [this]() { redo(); };
    toolbox.onDesignPresetMenu = [this]() {
        canvas.addControl(ControlType::PresetMenu, canvasViewport.getViewArea().getCentre());
        // Apply current palette colors to preset menu
        if (auto* ctrl = canvas.getSelectedControl()) {
            auto& data = ctrl->getData();
            data.knobOuterColour = palettePrimary;
            data.knobInnerColour = paletteSecondary;
            data.knobIndicatorColour = paletteAccent;
            ctrl->repaint();
        }
    };
    toolbox.onApplyTemplate = [this](const juce::String& name) { applyTemplate(name); };
    toolbox.onAlignRow = [this]() { canvas.alignSelectedRow(); };
    toolbox.onCenterControl = [this]() { canvas.centerSelectedControl(); };
    toolbox.onMoveRowModeChanged = [this](bool moveRow) { canvas.moveRowMode = moveRow; };
    toolbox.onPaletteSelected = [this](juce::Colour primary, juce::Colour secondary, juce::Colour accent) {
        palettePrimary = primary;
        paletteSecondary = secondary;
        paletteAccent = accent;
    };
    
    addAndMakeVisible(toolbox);
    
    // Setup canvas viewport
    canvasViewport.setViewedComponent(&canvas, false);
    canvasViewport.setScrollBarsShown(true, true);
    addAndMakeVisible(canvasViewport);
    
    // Setup property panel
    propertyPanel.setProjectData(&projectData);
    propertyPanel.onPaletteChanged = [this](juce::Colour primary, juce::Colour secondary, juce::Colour accent) {
        palettePrimary = primary;
        paletteSecondary = secondary;
        paletteAccent = accent;
        
        // Update the currently selected palette slot with these colors
        toolbox.updateSelectedPalette(primary, secondary, accent);
    };
    propertyPanel.onSaveStyle = [this](juce::Colour outer, juce::Colour inner, juce::Colour indicator) {
        toolbox.saveCurrentStyle(outer, inner, indicator);
    };
    propertyPanel.onStyleChangedForRow = [this](int style) {
        canvas.applyStyleToRow(style);
    };
    propertyPanel.onPropertyChanged = [this]() {
        canvas.setSize(projectData.canvasWidth, projectData.canvasHeight);
        canvas.repaint();
    };
    propertyPanel.onSaveKnobToCollection = [this](const juce::String& name, juce::Colour outer, juce::Colour inner, juce::Colour indicator) {
        toolbox.saveKnobStyleToCollection(name, outer, inner, indicator);
    };
    propertyPanel.onCopyColorToNewControls = [this](juce::Colour outer, juce::Colour inner, juce::Colour indicator) {
        // Set palette colors so new controls use these colors
        palettePrimary = outer;
        paletteSecondary = inner;
        paletteAccent = indicator;
        // Also update the toolbox palette
        toolbox.updateSelectedPalette(outer, inner, indicator);
    };
    toolbox.onExportToPlugin = [this]() { exportToPlugin(); };
    toolbox.onSendToWorkbench = [this]() { sendToWorkbench(); };
    addAndMakeVisible(propertyPanel);
    
    // Connect canvas selection to property panel - also apply current palette if control clicked
    canvas.onControlSelected = [this](DraggableControl* ctrl) {
        if (ctrl) {
            // Apply current palette colors to the selected control
            auto& data = ctrl->getData();
            data.knobOuterColour = palettePrimary;
            data.knobInnerColour = paletteSecondary;
            data.knobIndicatorColour = paletteAccent;
            
            if (data.type == ControlType::ToggleButton || data.type == ControlType::TextButton) {
                data.onOuterColour = paletteAccent;
                data.onInnerColour = paletteSecondary.brighter(0.3f);
                data.onIndicatorColour = paletteAccent.brighter(0.5f);
            }
            ctrl->repaint();
        }
        propertyPanel.setSelectedControl(ctrl);
    };
    
    // Connect click-to-place callback
    canvas.onPlaceControl = [this](ControlType type, juce::Point<int> pos) {
        canvas.addControl(type, pos);
        
        // Apply palette colors to new control
        if (auto* ctrl = canvas.getSelectedControl()) {
            auto& data = ctrl->getData();
            data.knobOuterColour = palettePrimary;
            data.knobInnerColour = paletteSecondary;
            data.knobIndicatorColour = paletteAccent;
            
            if (type == ControlType::ToggleButton || type == ControlType::TextButton) {
                data.onOuterColour = paletteAccent;
                data.onInnerColour = paletteSecondary.brighter(0.3f);
                data.onIndicatorColour = paletteAccent.brighter(0.5f);
            }
            ctrl->repaint();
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
}

void MainComponent::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff0f1a1a));
}

void MainComponent::resized() {
    auto area = getLocalBounds();
    
    // Left toolbox
    toolbox.setBounds(area.removeFromLeft(180));
    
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
    
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc) {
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
    
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [this, chooser](const juce::FileChooser& fc) {
            auto folder = fc.getResult();
            if (folder.isDirectory()) {
                // Load knobs into toolbox
                toolbox.loadKnobsFromFolder(folder);
                
                // Also update project data
                projectData.knobImagePaths.clear();
                auto pngFiles = folder.findChildFiles(juce::File::findFiles, false, "*.png");
                for (auto& file : pngFiles) {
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
    DBG("saveProject: Before sync, projectData has " + juce::String((int)projectData.controls.size()) + " controls");
    canvas.syncControlDataToProject();
    DBG("saveProject: After sync, projectData has " + juce::String((int)projectData.controls.size()) + " controls");
    
    auto chooser = std::make_shared<juce::FileChooser>(
        "Save Project",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
        "*.vstdesign");
    
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc) {
            auto file = fc.getResult();
            if (file != juce::File()) {
                auto saveFile = file.withFileExtension("vstdesign");
                if (projectData.saveToFile(saveFile)) {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::MessageBoxIconType::InfoIcon,
                        "Project Saved",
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
    
    auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    
    chooser->launchAsync(flags, [this, chooser](const juce::FileChooser& fc) {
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

void MainComponent::exportCode()
{
    // Sync control data
    canvas.syncControlDataToProject();

    // Ask for concept + API key
    juce::AlertWindow w("Export with AI",
                        "Describe the plugin you want, paste your Anthropic API key, then choose a folder.",
                        juce::AlertWindow::NoIcon);

    w.addTextEditor("concept",
                    lastConcept.isEmpty() ? "Dark lo-fi reverb with shimmer" : lastConcept,
                    "Concept:");

    w.addTextEditor("apikey",
                    lastApiKey,
                    "Anthropic API key:");

    if (auto* ed = w.getTextEditor("apikey"))
        ed->setPasswordCharacter(0x2022);

    w.addButton("Continue", 1);
    w.addButton("Cancel", 0);

    if (w.runModalLoop() == 0)
        return;

    lastConcept = w.getTextEditorContents("concept").trim();
    lastApiKey  = w.getTextEditorContents("apikey").trim();

    if (lastConcept.isEmpty() || lastApiKey.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
                                              "Export",
                                              "Concept and API key are required.");
        return;
    }

    auto chooser = std::make_shared<juce::FileChooser>(
        "Export Complete VST Project To Folder",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory));

    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [this, chooser](const juce::FileChooser& fc)
        {
            auto folder = fc.getResult();
            if (!folder.isDirectory())
                return;

            const auto targetFolder = folder;

            juce::String pluginName = projectData.pluginName.isEmpty() ? "MyPlugin" : projectData.pluginName;

            const bool ok = CodeExporter::exportWithAI(projectData, targetFolder, lastConcept, lastApiKey);

            juce::AlertWindow::showMessageBoxAsync(
                ok ? juce::MessageBoxIconType::InfoIcon : juce::MessageBoxIconType::WarningIcon,
                ok ? "VST Project Exported!" : "Export Failed",
                ok ? ("Project exported to:\n" + targetFolder.getChildFile(pluginName).getFullPathName())
                   : "Failed to export project files (see Debug output).");
        });
}


void MainComponent::onCanvasClicked(juce::Point<int> position) {
    if (placingControl) {
        canvas.addControl(pendingControlType, position);
        placingControl = false;
    }
}

bool MainComponent::keyPressed(const juce::KeyPress& key, juce::Component*) {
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
    if (auto* ctrl = canvas.getSelectedControl()) {
        clipboard = std::make_unique<ControlData>(ctrl->getData());
    }
}

void MainComponent::pasteControl() {
    if (!clipboard) return;
    
    // Create new control with offset position
    ControlData data = *clipboard;
    data.id = projectData.generateControlId();
    data.bounds.translate(20, 20);  // Offset so it's visible
    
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
    juce::File knobsDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                          .getChildFile("VSTDesigner").getChildFile("Knobs");
    
    if (knobsDir.isDirectory()) {
        toolbox.loadKnobsFromFolder(knobsDir);
    }
    
    // Also check Desktop/knobs as fallback
    juce::File desktopKnobs = juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
                              .getChildFile("knobs");
    if (desktopKnobs.isDirectory() && projectData.knobImagePaths.isEmpty()) {
        toolbox.loadKnobsFromFolder(desktopKnobs);
    }
}

void MainComponent::autoLoadRandomBackground() {
    // Look for "suno covers" folder on Desktop
    juce::File coversDir = juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
                           .getChildFile("suno covers");
    
    if (!coversDir.isDirectory()) {
        // Try without space
        coversDir = juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
                    .getChildFile("sunocovers");
    }
    
    if (coversDir.isDirectory()) {
        // Find all image files
        auto imageFiles = coversDir.findChildFiles(juce::File::findFiles, false, "*.png;*.jpg;*.jpeg");
        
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

void MainComponent::applyTemplate(const juce::String& templateName) {
    // Handle clear
    if (templateName == "clear") {
        clearAllControls();
        lastPlacedPosition = {-1, -1};
        return;
    }
    
    // Templates add multiple controls - we'll track them all for undo
    int controlCountBefore = (int)projectData.controls.size();
    
    auto visibleArea = canvasViewport.getViewArea();
    int centerX = visibleArea.getCentreX();
    
    // Calculate Y position - if we have existing controls, place below them
    int placeY;
    if (projectData.controls.empty()) {
        placeY = visibleArea.getCentreY();
    } else {
        // Find the bottom-most control
        int maxBottom = 0;
        for (auto& ctrl : projectData.controls) {
            maxBottom = juce::jmax(maxBottom, ctrl.bounds.getBottom());
        }
        placeY = maxBottom + 30;  // 30px gap below last row
    }
    
    struct ControlInfo { 
        ControlType type; 
        juce::String label; 
        juce::String param;
        int x, y, w, h;
    };
    std::vector<ControlInfo> controls;
    
    juce::Random rng;
    int knobW = 70, knobH = 90;
    int spacing = 10;
    
    juce::StringArray knobLabels = {"FREQ", "RES", "DRIVE", "TONE", "DEPTH", "RATE", "DECAY", 
                                     "SIZE", "MIX", "ATTACK", "RELEASE", "MORPH", "WARP"};
    
    // Row presets - add rows of knobs/sliders
    if (templateName == "knobs1" || templateName == "knobs2" || 
        templateName == "knobs4" || templateName == "knobs6") {
        
        int numKnobs = 1;
        if (templateName == "knobs2") numKnobs = 2;
        else if (templateName == "knobs4") numKnobs = 4;
        else if (templateName == "knobs6") numKnobs = 6;
        
        int totalW = numKnobs * knobW + (numKnobs - 1) * spacing;
        int startX = centerX - totalW / 2;
        
        for (int i = 0; i < numKnobs; ++i) {
            juce::String label = knobLabels[i % knobLabels.size()];
            controls.push_back({
                ControlType::Knob, label, label.toLowerCase(),
                startX + i * (knobW + spacing), placeY, knobW, knobH
            });
        }
    } else if (templateName == "sliders1" || templateName == "sliders2") {
        int numSliders = (templateName == "sliders1") ? 1 : 2;
        int sliderW = 35, sliderH = 120;
        int totalW = numSliders * sliderW + (numSliders - 1) * spacing * 2;
        int startX = centerX - totalW / 2;
        
        juce::StringArray sliderLabels = {"60", "250", "1K", "4K", "8K", "16K"};
        
        for (int i = 0; i < numSliders; ++i) {
            juce::String label = sliderLabels[i % sliderLabels.size()];
            controls.push_back({
                ControlType::VerticalSlider, label, "slider" + juce::String(i),
                startX + i * (sliderW + spacing * 2), placeY, sliderW, sliderH
            });
        }
    } else if (templateName == "random") {
        // Generate random row of knobs
        int numKnobs = 3 + rng.nextInt(5);  // 3-7 knobs
        int totalW = numKnobs * knobW + (numKnobs - 1) * spacing;
        int startX = centerX - totalW / 2;
        
        for (int i = 0; i < numKnobs; ++i) {
            juce::String label = knobLabels[rng.nextInt(knobLabels.size())];
            controls.push_back({
                ControlType::Knob, label, label.toLowerCase() + juce::String(i),
                startX + i * (knobW + spacing), placeY, knobW, knobH
            });
        }
    }
    
    // Get selected knob image if any
    juce::String knobPath = toolbox.getSelectedKnobPath();
    
    for (auto& info : controls) {
        ControlData data;
        data.id = projectData.generateControlId();
        data.type = info.type;
        data.labelText = info.label;
        data.parameterName = info.param;
        data.bounds = juce::Rectangle<int>(info.x, info.y, info.w, info.h);
        if (info.type == ControlType::Knob)
            data.knobImagePath = knobPath;
        
        projectData.controls.push_back(data);
    }
    
    canvas.refreshFromProject();
    canvas.repaint();
    
    // Update last placed position to end of row for smart placement
    if (!controls.empty()) {
        auto& last = controls.back();
        lastPlacedPosition = {last.x, last.y};
        lastPlacedType = last.type;
        lastPlacedWidth = last.w;
    }
}

void MainComponent::undo() {
    // Remove the last control and save it for redo
    if (projectData.controls.empty()) return;
    
    // Remove from canvas and get the actual data with colors
    ControlData dataWithColors = canvas.removeLastControlAndGetData();
    
    // Save to redo stack (with real colors from the component)
    redoStack.push_back(dataWithColors);
    
    // Remove from project data
    projectData.controls.pop_back();
    
    propertyPanel.setSelectedControl(nullptr);
}

void MainComponent::redo() {
    // Restore the last undone control with all its colors
    if (redoStack.empty()) return;
    
    // Get the control from redo stack
    ControlData data = redoStack.back();
    redoStack.pop_back();
    
    // Add it back to data and canvas (preserves colors)
    projectData.controls.push_back(data);
    canvas.addControlFromData(data);
}

void MainComponent::exportToPlugin() {
    // Export UI to ChaoticReverb plugin project
    juce::File pluginDir("/Users/jade/CascadeProjects/ChaoticReverb");
    if (!pluginDir.isDirectory()) {
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::InfoIcon,
            "Export", "ChaoticReverb project not found. Create it first.");
        return;
    }
    
    // Generate PluginEditor code from current canvas
    CodeExporter exporter;
    juce::String code = exporter.generatePluginEditorCode(projectData);
    
    juce::File editorFile = pluginDir.getChildFile("Source/PluginEditor.cpp");
    editorFile.replaceWithText(code);
    
    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::InfoIcon,
        "Export Complete", "UI exported to ChaoticReverb/Source/PluginEditor.cpp");
}

void MainComponent::buildAndTest() {
    // First export the UI
    exportToPlugin();
    
    // Build the plugin using a shell script
    juce::File buildScript("/Users/jade/CascadeProjects/ChaoticReverb/build-and-test.sh");
    if (buildScript.existsAsFile()) {
        juce::ChildProcess process;
        process.start("/bin/bash " + buildScript.getFullPathName());
    } else {
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
            "Build Script Missing", 
            "Create build-and-test.sh in ChaoticReverb folder first.\n"
            "Or run: cd /Users/jade/CascadeProjects/ChaoticReverb/build && cmake --build . && open *.app");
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
    json << "  \"backgroundImagePath\": \"" << projectData.backgroundImagePath << "\",\n";
    json << "  \"canvasBackgroundColour\": \"" << projectData.canvasBackgroundColour.toString() << "\",\n";
    json << "  \"controls\": [\n";
    
    for (int i = 0; i < (int)projectData.controls.size(); ++i) {
        auto& ctrl = projectData.controls[i];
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
        json << "      \"knobOuterColour\": \"" << ctrl.knobOuterColour.toString() << "\",\n";
        json << "      \"knobInnerColour\": \"" << ctrl.knobInnerColour.toString() << "\",\n";
        json << "      \"knobIndicatorColour\": \"" << ctrl.knobIndicatorColour.toString() << "\",\n";
        json << "      \"dspTarget\": \"\"\n";
        json << "    }" << (i < (int)projectData.controls.size() - 1 ? "," : "") << "\n";
    }
    
    json << "  ]\n";
    json << "}\n";
    
    projectFile.replaceWithText(json);
    
    // Launch DSP Workbench
    juce::File workbenchApp = workbenchDir.getChildFile("build/DSPWorkbench_artefacts/Release/DSP Workbench.app");
    if (workbenchApp.exists()) {
        juce::Process::openDocument(workbenchApp.getFullPathName(), "");
        statusLabel.setText("Sent to DSP Workbench - " + juce::String((int)projectData.controls.size()) + " controls", juce::dontSendNotification);
    } else {
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
            "DSP Workbench Not Found", 
            "Build DSP Workbench first:\ncd /Users/jade/CascadeProjects/DSPWorkbench/build && cmake --build .");
    }
}
