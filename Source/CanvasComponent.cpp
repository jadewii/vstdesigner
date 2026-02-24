#include "CanvasComponent.h"

CanvasComponent::CanvasComponent(ProjectData& project)
    : projectData(project) {
    setSize(project.canvasWidth, project.canvasHeight);
}

void CanvasComponent::paint(juce::Graphics& g) {
    // Background color
    g.fillAll(projectData.canvasBackgroundColour);
    
    // Background image
    if (backgroundImage.isValid()) {
        g.drawImage(backgroundImage, getLocalBounds().toFloat(),
                    juce::RectanglePlacement::stretchToFit);
    }
    
    // Grid overlay (subtle)
    g.setColour(juce::Colour(0x15ffffff));
    for (int x = 0; x < getWidth(); x += 20)
        g.drawVerticalLine(x, 0, (float)getHeight());
    for (int y = 0; y < getHeight(); y += 20)
        g.drawHorizontalLine(y, 0, (float)getWidth());
    
}

void CanvasComponent::resized() {
    projectData.canvasWidth = getWidth();
    projectData.canvasHeight = getHeight();
}

void CanvasComponent::mouseDown(const juce::MouseEvent& e) {
    // Store click position for potential manual placement
    lastClickPosition = e.getPosition();
    
    // Click on empty space deselects
    clearSelection();
}

void CanvasComponent::setBackgroundImage(const juce::File& file) {
    if (file.existsAsFile()) {
        backgroundImage = juce::ImageFileFormat::loadFrom(file);
        projectData.backgroundImagePath = file.getFullPathName();
        
        // Auto-scale to typical VST plugin size (target ~800-1000px wide)
        // This represents the ACTUAL size the VST will be in a DAW
        if (backgroundImage.isValid()) {
            int imgW = backgroundImage.getWidth();
            int imgH = backgroundImage.getHeight();
            
            // Target a reasonable VST size - most plugins are 600-1200px wide
            const int targetW = 900;
            
            // Always scale to target width to get consistent VST sizing
            float scale = (float)targetW / (float)imgW;
            imgW = targetW;
            imgH = (int)(imgH * scale);
            
            // Cap height if still too tall
            if (imgH > 700) {
                scale = 700.0f / (float)imgH;
                imgH = 700;
                imgW = (int)(imgW * scale);
            }
            
            setSize(imgW, imgH);
            projectData.canvasWidth = imgW;
            projectData.canvasHeight = imgH;
        }
        repaint();
    }
}

void CanvasComponent::addControl(ControlType type, juce::Point<int> position) {
    ControlData data;
    data.id = projectData.generateControlId();
    data.type = type;
    
    // Default sizes based on type
    int w = 80, h = 80;
    switch (type) {
        case ControlType::Knob:
            w = 80; h = 100;
            data.labelText = "KNOB";
            break;
        case ControlType::HorizontalSlider:
            w = 200; h = 40;
            data.labelText = "SLIDER";
            break;
        case ControlType::VerticalSlider:
            w = 40; h = 150;
            data.labelText = "SLIDER";
            break;
        case ControlType::ToggleButton:
            w = 40; h = 40;  // Small square for round button
            data.labelText = "";
            break;
        case ControlType::TextButton:
            w = 100; h = 36;
            data.labelText = "BUTTON";
            break;
        case ControlType::Label:
            w = 100; h = 30;
            data.labelText = "Label";
            break;
        case ControlType::PresetMenu:
            w = 180; h = 30;
            data.labelText = "Preset";
            break;
    }
    
    data.bounds = juce::Rectangle<int>(position.x - w/2, position.y - h/2, w, h);
    data.parameterName = data.id;
    
    projectData.controls.push_back(data);
    
    // Pass copy of data - DraggableControl now owns its own copy
    auto ctrl = std::make_unique<DraggableControl>(data);
    ctrl->onSelected = [this](DraggableControl* c) { 
        selectControl(c); 
        lastDragPosition = c->getPosition();
        
        // Capture row members at drag start - only controls to the RIGHT of selected
        rowMembers.clear();
        rowStartY = c->getY();
        int selectedX = c->getX();
        int tolerance = 25;
        for (auto& ctrl : controlComponents) {
            if (ctrl->getData().type == c->getData().type) {
                if (std::abs(ctrl->getY() - rowStartY) < tolerance) {
                    // Only include controls to the right of (or equal to) selected
                    if (ctrl->getX() >= selectedX) {
                        rowMembers.push_back(ctrl.get());
                    }
                }
            }
        }
    };
    ctrl->onMoved = [this](DraggableControl* c) { 
        auto currentPos = c->getPosition();
        auto delta = currentPos - lastDragPosition;
        // Only move row if moveRowMode is enabled
        if (moveRowMode) {
            moveRowWithControl(c, delta);
        }
        lastDragPosition = currentPos;
        repaint(); 
    };
    addAndMakeVisible(*ctrl);
    controlComponents.push_back(std::move(ctrl));

    // Select the control but DON'T trigger onControlSelected (which would record snapshot + apply colors)
    if (selectedControl)
        selectedControl->setSelected(false);
    selectedControl = controlComponents.back().get();
    selectedControl->setSelected(true);
}

void CanvasComponent::deleteSelectedControl() {
    if (selectedControl == nullptr) return;
    
    // Find and remove from project data
    auto& ctrls = projectData.controls;
    ctrls.erase(std::remove_if(ctrls.begin(), ctrls.end(),
        [this](const ControlData& d) { return d.id == selectedControl->getData().id; }),
        ctrls.end());
    
    // Find and remove component
    controlComponents.erase(std::remove_if(controlComponents.begin(), controlComponents.end(),
        [this](const std::unique_ptr<DraggableControl>& c) { return c.get() == selectedControl; }),
        controlComponents.end());
    
    selectedControl = nullptr;
    if (onControlSelected)
        onControlSelected(nullptr);
}

void CanvasComponent::clearSelection() {
    if (selectedControl) {
        selectedControl->setSelected(false);
        selectedControl = nullptr;
        if (onControlSelected)
            onControlSelected(nullptr);
    }
}

void CanvasComponent::selectControl(DraggableControl* ctrl) {
    if (selectedControl)
        selectedControl->setSelected(false);
    
    selectedControl = ctrl;
    if (selectedControl)
        selectedControl->setSelected(true);
    
    if (onControlSelected)
        onControlSelected(ctrl);
}

void CanvasComponent::moveRowWithControl(DraggableControl* movedCtrl, juce::Point<int> delta) {
    if (delta.x == 0 && delta.y == 0) return;
    
    // Only move controls that were captured in rowMembers at drag start
    for (auto* ctrl : rowMembers) {
        if (ctrl == movedCtrl) continue;  // Skip the one being dragged
        
        // Move this control by the same delta
        ctrl->setTopLeftPosition(ctrl->getPosition() + delta);
        ctrl->getData().bounds = ctrl->getBounds();
    }
}

void CanvasComponent::applyStyleToRow(int style) {
    if (!selectedControl) return;
    
    int targetY = selectedControl->getY();
    ControlType type = selectedControl->getData().type;
    int tolerance = 50;
    
    for (auto& ctrl : controlComponents) {
        if (ctrl->getData().type == type) {
            int ctrlY = ctrl->getY();
            if (std::abs(ctrlY - targetY) < tolerance) {
                if (type == ControlType::VerticalSlider || type == ControlType::HorizontalSlider) {
                    ctrl->getData().thumbStyle = style;
                } else if (type == ControlType::ToggleButton) {
                    ctrl->getData().buttonShape = style;
                }
                ctrl->repaint();
            }
        }
    }
}

void CanvasComponent::centerSelectedControl() {
    if (!selectedControl) return;
    
    int canvasW = getWidth();
    int ctrlW = selectedControl->getWidth();
    int newX = (canvasW - ctrlW) / 2;
    int currentY = selectedControl->getY();
    
    selectedControl->setTopLeftPosition(newX, currentY);
    selectedControl->getData().bounds = selectedControl->getBounds();
    repaint();
}

void CanvasComponent::alignSelectedRow() {
    if (!selectedControl) return;
    
    int targetY = selectedControl->getY();
    ControlType type = selectedControl->getData().type;
    int tolerance = 50;  // Controls within 50px vertically are considered same row
    
    // Collect all controls in this row
    std::vector<DraggableControl*> rowControls;
    for (auto& ctrl : controlComponents) {
        if (ctrl->getData().type == type) {
            int ctrlY = ctrl->getY();
            if (std::abs(ctrlY - targetY) < tolerance) {
                rowControls.push_back(ctrl.get());
            }
        }
    }
    
    if (rowControls.size() < 2) {
        // Just align the single control
        for (auto* ctrl : rowControls) {
            ctrl->setTopLeftPosition(ctrl->getX(), targetY);
            ctrl->getData().bounds = ctrl->getBounds();
        }
        repaint();
        return;
    }
    
    // Sort by X position (left to right)
    std::sort(rowControls.begin(), rowControls.end(), 
        [](DraggableControl* a, DraggableControl* b) { return a->getX() < b->getX(); });
    
    // Calculate total width of all controls
    int totalControlWidth = 0;
    for (auto* ctrl : rowControls) {
        totalControlWidth += ctrl->getWidth();
    }
    
    // Get the leftmost and rightmost positions
    int leftX = rowControls.front()->getX();
    int rightX = rowControls.back()->getRight();
    int totalSpan = rightX - leftX;
    
    // Calculate equal spacing between controls
    int totalGapSpace = totalSpan - totalControlWidth;
    int numGaps = (int)rowControls.size() - 1;
    int equalGap = numGaps > 0 ? totalGapSpace / numGaps : 0;
    
    // Reposition controls with equal spacing, all at same Y
    int currentX = leftX;
    for (auto* ctrl : rowControls) {
        ctrl->setTopLeftPosition(currentX, targetY);
        ctrl->getData().bounds = ctrl->getBounds();
        currentX += ctrl->getWidth() + equalGap;
    }
    
    repaint();
}

void CanvasComponent::refreshFromProject() {
    controlComponents.clear();

    for (auto& data : projectData.controls) {
        // Ensure every control has a valid ID when loading
        if (data.id.isEmpty()) {
            data.id = projectData.generateControlId();
            DBG("WARNING: Control loaded without ID, generated: " + data.id);
        }

        auto ctrl = std::make_unique<DraggableControl>(data);
        ctrl->onSelected = [this](DraggableControl* c) { 
            selectControl(c); 
            lastDragPosition = c->getPosition();
            
            // Capture row members at drag start - only controls to the RIGHT of selected
            rowMembers.clear();
            rowStartY = c->getY();
            int selectedX = c->getX();
            int tolerance = 25;
            for (auto& ctrl : controlComponents) {
                if (ctrl->getData().type == c->getData().type) {
                    if (std::abs(ctrl->getY() - rowStartY) < tolerance) {
                        if (ctrl->getX() >= selectedX) {
                            rowMembers.push_back(ctrl.get());
                        }
                    }
                }
            }
        };
        ctrl->onMoved = [this](DraggableControl* c) { 
            auto currentPos = c->getPosition();
            auto delta = currentPos - lastDragPosition;
            if (moveRowMode) {
                moveRowWithControl(c, delta);
            }
            lastDragPosition = currentPos;
            repaint(); 
        };
        addAndMakeVisible(*ctrl);
        controlComponents.push_back(std::move(ctrl));
    }
    
    if (!projectData.backgroundImagePath.isEmpty()) {
        juce::File bgFile(projectData.backgroundImagePath);
        if (bgFile.existsAsFile()) {
            backgroundImage = juce::ImageFileFormat::loadFrom(bgFile);
        }
    }
    
    setSize(projectData.canvasWidth, projectData.canvasHeight);
    repaint();
}

void CanvasComponent::syncControlDataToProject() {
    // Sync all control data from components back to projectData.controls
    DBG("syncControlDataToProject: syncing " + juce::String((int)controlComponents.size()) + " controls");
    projectData.controls.clear();
    for (auto& ctrl : controlComponents) {
        auto& data = ctrl->getData();
        DBG("  Control " + data.id + " at (" + juce::String(data.bounds.getX()) + ", " + juce::String(data.bounds.getY()) + ")");
        projectData.controls.push_back(data);
    }
}

ControlData CanvasComponent::removeLastControlAndGetData() {
    ControlData data;
    if (controlComponents.empty()) return data;
    
    // Get the data from the actual control (has the real colors)
    data = controlComponents.back()->getData();
    
    // If the last control is selected, clear selection
    if (selectedControl == controlComponents.back().get()) {
        selectedControl = nullptr;
        if (onControlSelected)
            onControlSelected(nullptr);
    }
    
    // Remove the last control component
    controlComponents.pop_back();
    repaint();
    
    return data;
}

void CanvasComponent::addControlFromData(const ControlData& data) {
    // Add control from existing data (preserves all colors, etc.)
    auto ctrl = std::make_unique<DraggableControl>(data);
    ctrl->onSelected = [this](DraggableControl* c) { 
        selectControl(c); 
        lastDragPosition = c->getPosition();
        
        rowMembers.clear();
        rowStartY = c->getY();
        int selectedX = c->getX();
        int tolerance = 25;
        for (auto& ctrl : controlComponents) {
            if (ctrl->getData().type == c->getData().type) {
                if (std::abs(ctrl->getY() - rowStartY) < tolerance) {
                    if (ctrl->getX() >= selectedX) {
                        rowMembers.push_back(ctrl.get());
                    }
                }
            }
        }
    };
    ctrl->onMoved = [this](DraggableControl* c) { 
        auto currentPos = c->getPosition();
        auto delta = currentPos - lastDragPosition;
        if (moveRowMode) {
            moveRowWithControl(c, delta);
        }
        lastDragPosition = currentPos;
        repaint(); 
    };
    addAndMakeVisible(*ctrl);
    controlComponents.push_back(std::move(ctrl));
    repaint();
}
