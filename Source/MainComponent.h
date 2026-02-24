#pragma once
#include <JuceHeader.h>
#include "ProjectData.h"
#include "CanvasComponent.h"
#include "ToolboxComponent.h"
#include "PropertiesPanel.h"
#include "CodeExporter.h"
#include "PresetManager.h"

class MainComponent : public juce::Component,
                      public juce::KeyListener {
public:
    MainComponent();
    ~MainComponent() override = default;
    
    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;
    
private:
    ProjectData projectData;
    
    ToolboxComponent toolbox;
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
    juce::Colour palettePrimary = juce::Colour(0xff3a3a4a);    // Outer/background
    juce::Colour paletteSecondary = juce::Colour(0xff2a2a3a);  // Inner/face
    juce::Colour paletteAccent = juce::Colour(0xff7ac0a0);     // Indicator/highlight
    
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
    void applyTemplate(const juce::String& templateName);
    void clearAllControls();
    void autoLoadKnobs();
    void autoLoadRandomBackground();
    
    // Template variation tracking
    std::map<juce::String, int> templateVariationIndex;
    
    int currentZoom = 100;
    int baseCanvasWidth = 800;
    int baseCanvasHeight = 600;
    
    // Clipboard for copy/paste
    std::unique_ptr<ControlData> clipboard;

    // Preset management
    std::unique_ptr<PresetManager> presetManager;
    void setupPresetCallbacks(DraggableControl* presetControl);

    void onCanvasClicked(juce::Point<int> position);
    void copySelectedControl();
    void pasteControl();
    void exportToPlugin();
    void buildAndTest();
    void sendToWorkbench();
    
    juce::Label statusLabel;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
