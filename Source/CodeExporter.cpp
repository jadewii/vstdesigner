#include "CodeExporter.h"

juce::String CodeExporter::getControlTypeName(ControlType type) {
    switch (type) {
        case ControlType::Knob: return "Slider";
        case ControlType::HorizontalSlider: return "Slider";
        case ControlType::VerticalSlider: return "Slider";
        case ControlType::ToggleButton: return "ToggleButton";
        case ControlType::TextButton: return "TextButton";
        case ControlType::Label: return "Label";
    }
    return "Component";
}

juce::String CodeExporter::getSliderStyleName(ControlType type) {
    switch (type) {
        case ControlType::Knob: return "RotaryHorizontalVerticalDrag";
        case ControlType::HorizontalSlider: return "LinearHorizontal";
        case ControlType::VerticalSlider: return "LinearVertical";
        default: return "";
    }
}

juce::String CodeExporter::generatePluginEditorH(const ProjectData& project) {
    juce::String code;

    code << "#pragma once\n";
    code << "#include \"PluginProcessor.h\"\n\n";
    code << "class " << project.pluginName << "AudioProcessorEditor : public juce::AudioProcessorEditor {\n";
    code << "public:\n";
    code << "  explicit " << project.pluginName << "AudioProcessorEditor(" << project.pluginName << "AudioProcessor&);\n";
    code << "  ~" << project.pluginName << "AudioProcessorEditor() override;\n";
    code << "  void paint(juce::Graphics&) override;\n";
    code << "  void resized() override;\n\n";
    code << "private:\n";
    code << "  " << project.pluginName << "AudioProcessor& processorRef;\n\n";

    // Track declared members to prevent duplicates
    juce::StringArray declaredMembers;

    // Declare controls
    for (const auto& ctrl : project.controls) {
        // Skip if already declared
        if (declaredMembers.contains(ctrl.id)) continue;

        juce::String typeName = getControlTypeName(ctrl.type);
        code << "  juce::" << typeName << " " << ctrl.id << ";\n";
        declaredMembers.add(ctrl.id);

        // Add label for sliders/knobs
        if (ctrl.type == ControlType::Knob ||
            ctrl.type == ControlType::HorizontalSlider ||
            ctrl.type == ControlType::VerticalSlider) {
            juce::String labelId = ctrl.id + "Label";
            if (!declaredMembers.contains(labelId)) {
                code << "  juce::Label " << labelId << ";\n";
                declaredMembers.add(labelId);
            }
        }
    }

    code << "\n  // Parameter attachments\n";
    code << "  using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;\n";
    code << "  using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;\n";

    declaredMembers.clear();
    for (const auto& ctrl : project.controls) {
        juce::String attId = ctrl.id + "Att";
        if (declaredMembers.contains(attId)) continue;

        if (ctrl.type == ControlType::Knob ||
            ctrl.type == ControlType::HorizontalSlider ||
            ctrl.type == ControlType::VerticalSlider) {
            code << "  std::unique_ptr<SliderAttachment> " << attId << ";\n";
            declaredMembers.add(attId);
        } else if (ctrl.type == ControlType::ToggleButton) {
            code << "  std::unique_ptr<ButtonAttachment> " << attId << ";\n";
            declaredMembers.add(attId);
        }
    }

    code << "\n  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(" << project.pluginName << "AudioProcessorEditor)\n";
    code << "};\n";

    return code;
}

juce::String CodeExporter::generatePluginEditorCpp(const ProjectData& project) {
    juce::String code;

    code << "#include \"PluginEditor.h\"\n";
    code << "#include \"BinaryData.h\"\n\n";

    // Constructor
    code << project.pluginName << "AudioProcessorEditor::" << project.pluginName << "AudioProcessorEditor("
         << project.pluginName << "AudioProcessor& p)\n";
    code << "    : AudioProcessorEditor(&p), processorRef(p) {\n";
    code << "  setSize(" << project.canvasWidth << ", " << project.canvasHeight << ");\n\n";

    // Track initialized controls to prevent duplicates
    juce::StringArray initializedControls;

    // Setup each control
    for (const auto& ctrl : project.controls) {
        // Skip if already initialized
        if (initializedControls.contains(ctrl.id)) continue;

        if (ctrl.type == ControlType::Knob ||
            ctrl.type == ControlType::HorizontalSlider ||
            ctrl.type == ControlType::VerticalSlider) {
            code << "  // " << ctrl.labelText << "\n";
            code << "  " << ctrl.id << ".setSliderStyle(juce::Slider::" << getSliderStyleName(ctrl.type) << ");\n";
            code << "  " << ctrl.id << ".setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);\n";
            if (ctrl.type == ControlType::Knob) {
                code << "  " << ctrl.id << ".setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,\n";
                code << "                          juce::MathConstants<float>::pi * 2.75f, true);\n";
            }
            code << "  addAndMakeVisible(" << ctrl.id << ");\n";
            code << "  " << ctrl.id << "Label.setText(\"" << ctrl.labelText << "\", juce::dontSendNotification);\n";
            code << "  " << ctrl.id << "Label.setFont(juce::Font(" << ctrl.fontSize << "f, juce::Font::bold));\n";
            code << "  " << ctrl.id << "Label.setColour(juce::Label::textColourId, juce::Colour("
                 << ctrl.textColour.toString() << "));\n";
            code << "  " << ctrl.id << "Label.setJustificationType(juce::Justification::centred);\n";
            code << "  addAndMakeVisible(" << ctrl.id << "Label);\n";
            code << "  " << ctrl.id << "Att = std::make_unique<SliderAttachment>(processorRef.getApvts(), \""
                 << ctrl.parameterName << "\", " << ctrl.id << ");\n\n";
            initializedControls.add(ctrl.id);
        } else if (ctrl.type == ControlType::ToggleButton) {
            code << "  // " << ctrl.labelText << "\n";
            code << "  " << ctrl.id << ".setButtonText(\"" << ctrl.labelText << "\");\n";
            code << "  addAndMakeVisible(" << ctrl.id << ");\n";
            code << "  " << ctrl.id << "Att = std::make_unique<ButtonAttachment>(processorRef.getApvts(), \""
                 << ctrl.parameterName << "\", " << ctrl.id << ");\n\n";
            initializedControls.add(ctrl.id);
        } else if (ctrl.type == ControlType::TextButton) {
            code << "  // " << ctrl.labelText << "\n";
            code << "  " << ctrl.id << ".setButtonText(\"" << ctrl.labelText << "\");\n";
            code << "  addAndMakeVisible(" << ctrl.id << ");\n\n";
            initializedControls.add(ctrl.id);
        } else if (ctrl.type == ControlType::Label) {
            code << "  // " << ctrl.labelText << "\n";
            code << "  " << ctrl.id << ".setText(\"" << ctrl.labelText << "\", juce::dontSendNotification);\n";
            code << "  " << ctrl.id << ".setFont(juce::Font(" << ctrl.fontSize << "f, juce::Font::bold));\n";
            code << "  " << ctrl.id << ".setColour(juce::Label::textColourId, juce::Colour("
                 << ctrl.textColour.toString() << "));\n";
            code << "  " << ctrl.id << ".setJustificationType(juce::Justification::centred);\n";
            code << "  addAndMakeVisible(" << ctrl.id << ");\n\n";
            initializedControls.add(ctrl.id);
        }
    }

    code << "}\n\n";

    // Destructor
    code << project.pluginName << "AudioProcessorEditor::~" << project.pluginName << "AudioProcessorEditor() {}\n\n";

    // Paint
    code << "void " << project.pluginName << "AudioProcessorEditor::paint(juce::Graphics& g) {\n";
    code << "  g.fillAll(juce::Colour(0xff1a1a2e));\n";
    code << "#if JUCE_TARGET_HAS_BINARY_DATA\n";
    code << "  if (BinaryData::background_pngSize > 0) {\n";
    code << "    juce::Image bg = juce::ImageCache::getFromMemory(\n";
    code << "        BinaryData::background_png, (int)BinaryData::background_pngSize);\n";
    code << "    if (bg.isValid())\n";
    code << "      g.drawImage(bg, getLocalBounds().toFloat(),\n";
    code << "                  juce::RectanglePlacement::stretchToFit);\n";
    code << "  }\n";
    code << "#endif\n";
    code << "}\n\n";

    // Resized
    code << "void " << project.pluginName << "AudioProcessorEditor::resized() {\n";

    juce::StringArray positionedControls;
    for (const auto& ctrl : project.controls) {
        // Skip if already positioned
        if (positionedControls.contains(ctrl.id)) continue;

        code << "  " << ctrl.id << ".setBounds("
             << ctrl.bounds.getX() << ", " << ctrl.bounds.getY() << ", "
             << ctrl.bounds.getWidth() << ", " << ctrl.bounds.getHeight() << ");\n";

        // Label positioning for knobs/sliders
        if (ctrl.type == ControlType::Knob) {
            code << "  " << ctrl.id << "Label.setBounds("
                 << ctrl.bounds.getX() << ", " << (ctrl.bounds.getBottom() - 20) << ", "
                 << ctrl.bounds.getWidth() << ", 20);\n";
        } else if (ctrl.type == ControlType::HorizontalSlider || ctrl.type == ControlType::VerticalSlider) {
            code << "  " << ctrl.id << "Label.setBounds("
                 << ctrl.bounds.getX() << ", " << (ctrl.bounds.getY() - 18) << ", "
                 << ctrl.bounds.getWidth() << ", 18);\n";
        }
        positionedControls.add(ctrl.id);
    }

    code << "}\n";

    return code;
}

bool CodeExporter::exportToFolder(const ProjectData& project, const juce::File& folder) {
    if (!folder.isDirectory())
        folder.createDirectory();
    
    auto headerFile = folder.getChildFile("PluginEditor.h");
    auto cppFile = folder.getChildFile("PluginEditor.cpp");
    
    bool success = true;
    success &= headerFile.replaceWithText(generatePluginEditorH(project));
    success &= cppFile.replaceWithText(generatePluginEditorCpp(project));
    
    return success;
}

juce::String CodeExporter::colourToHex(juce::Colour c) {
    return "0x" + c.toString();
}

juce::String CodeExporter::generatePluginProcessorH(const ProjectData& project, const AIDSPPlan&) {
    juce::String code;
    juce::String name = project.pluginName.isEmpty() ? "MyPlugin" : project.pluginName;
    
    code << "#pragma once\n";
    code << "#include <JuceHeader.h>\n\n";
    code << "class " << name << "AudioProcessor : public juce::AudioProcessor {\n";
    code << "public:\n";
    code << "    " << name << "AudioProcessor();\n";
    code << "    ~" << name << "AudioProcessor() override;\n\n";
    code << "    void prepareToPlay(double sampleRate, int samplesPerBlock) override;\n";
    code << "    void releaseResources() override;\n";
    code << "    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;\n\n";
    code << "    juce::AudioProcessorEditor* createEditor() override;\n";
    code << "    bool hasEditor() const override { return true; }\n\n";
    code << "    const juce::String getName() const override { return JucePlugin_Name; }\n";
    code << "    bool acceptsMidi() const override { return false; }\n";
    code << "    bool producesMidi() const override { return false; }\n";
    code << "    double getTailLengthSeconds() const override { return 0.0; }\n\n";
    code << "    int getNumPrograms() override { return 1; }\n";
    code << "    int getCurrentProgram() override { return 0; }\n";
    code << "    void setCurrentProgram(int) override {}\n";
    code << "    const juce::String getProgramName(int) override { return {}; }\n";
    code << "    void changeProgramName(int, const juce::String&) override {}\n\n";
    code << "    void getStateInformation(juce::MemoryBlock& destData) override;\n";
    code << "    void setStateInformation(const void* data, int sizeInBytes) override;\n\n";
    code << "    juce::AudioProcessorValueTreeState& getApvts() { return apvts; }\n\n";
    code << "private:\n";
    code << "    juce::AudioProcessorValueTreeState apvts;\n";
    code << "    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();\n\n";
    code << "    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(" << name << "AudioProcessor)\n";
    code << "};\n";
    
    return code;
}

juce::String CodeExporter::generatePluginProcessorCpp(const ProjectData& project, const AIDSPPlan&) {
    juce::String code;
    juce::String name = project.pluginName.isEmpty() ? "MyPlugin" : project.pluginName;
    
    code << "#include \"PluginProcessor.h\"\n";
    code << "#include \"PluginEditor.h\"\n\n";
    
    // Constructor
    code << name << "AudioProcessor::" << name << "AudioProcessor()\n";
    code << "    : AudioProcessor(BusesProperties()\n";
    code << "        .withInput(\"Input\", juce::AudioChannelSet::stereo(), true)\n";
    code << "        .withOutput(\"Output\", juce::AudioChannelSet::stereo(), true)),\n";
    code << "      apvts(*this, nullptr, \"Parameters\", createParameterLayout()) {\n";
    code << "}\n\n";
    
    code << name << "AudioProcessor::~" << name << "AudioProcessor() {}\n\n";
    
    // Parameter layout
    code << "juce::AudioProcessorValueTreeState::ParameterLayout " << name << "AudioProcessor::createParameterLayout() {\n";
    code << "    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;\n\n";
    
    for (const auto& ctrl : project.controls) {
        if (ctrl.type == ControlType::Knob || 
            ctrl.type == ControlType::HorizontalSlider ||
            ctrl.type == ControlType::VerticalSlider) {
            code << "    params.push_back(std::make_unique<juce::AudioParameterFloat>(\n";
            code << "        \"" << ctrl.parameterName << "\", \"" << ctrl.labelText << "\",\n";
            code << "        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));\n\n";
        } else if (ctrl.type == ControlType::ToggleButton) {
            code << "    params.push_back(std::make_unique<juce::AudioParameterBool>(\n";
            code << "        \"" << ctrl.parameterName << "\", \"" << ctrl.labelText << "\", false));\n\n";
        }
    }
    
    code << "    return { params.begin(), params.end() };\n";
    code << "}\n\n";
    
    // Prepare to play
    code << "void " << name << "AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {\n";
    code << "    // TODO: Initialize your DSP here\n";
    code << "    juce::ignoreUnused(sampleRate, samplesPerBlock);\n";
    code << "}\n\n";
    
    code << "void " << name << "AudioProcessor::releaseResources() {}\n\n";
    
    // Process block - the main DSP function
    code << "void " << name << "AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {\n";
    code << "    juce::ignoreUnused(midiMessages);\n";
    code << "    juce::ScopedNoDenormals noDenormals;\n\n";
    code << "    // Get parameter values\n";
    
    for (const auto& ctrl : project.controls) {
        if (ctrl.type == ControlType::Knob || 
            ctrl.type == ControlType::HorizontalSlider ||
            ctrl.type == ControlType::VerticalSlider) {
            code << "    float " << ctrl.parameterName << " = apvts.getRawParameterValue(\"" << ctrl.parameterName << "\")->load();\n";
        } else if (ctrl.type == ControlType::ToggleButton) {
            code << "    bool " << ctrl.parameterName << " = apvts.getRawParameterValue(\"" << ctrl.parameterName << "\")->load() > 0.5f;\n";
        }
    }
    
    code << "\n    // TODO: Add your DSP processing here\n";
    code << "    // Example: Simple gain control using first parameter\n";
    code << "    // for (int channel = 0; channel < buffer.getNumChannels(); ++channel) {\n";
    code << "    //     auto* channelData = buffer.getWritePointer(channel);\n";
    code << "    //     for (int sample = 0; sample < buffer.getNumSamples(); ++sample) {\n";
    code << "    //         channelData[sample] *= someParameter;\n";
    code << "    //     }\n";
    code << "    // }\n";
    code << "}\n\n";
    
    // Create editor
    code << "juce::AudioProcessorEditor* " << name << "AudioProcessor::createEditor() {\n";
    code << "    return new " << name << "AudioProcessorEditor(*this);\n";
    code << "}\n\n";
    
    // State save/load
    code << "void " << name << "AudioProcessor::getStateInformation(juce::MemoryBlock& destData) {\n";
    code << "    auto state = apvts.copyState();\n";
    code << "    std::unique_ptr<juce::XmlElement> xml(state.createXml());\n";
    code << "    copyXmlToBinary(*xml, destData);\n";
    code << "}\n\n";
    
    code << "void " << name << "AudioProcessor::setStateInformation(const void* data, int sizeInBytes) {\n";
    code << "    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));\n";
    code << "    if (xml && xml->hasTagName(apvts.state.getType()))\n";
    code << "        apvts.replaceState(juce::ValueTree::fromXml(*xml));\n";
    code << "}\n\n";
    
    code << "juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {\n";
    code << "    return new " << name << "AudioProcessor();\n";
    code << "}\n";
    
    return code;
}

juce::String CodeExporter::generateCMakeLists(const ProjectData& project) {
    juce::String code;
    juce::String name = project.pluginName.isEmpty() ? "MyPlugin" : project.pluginName;
    juce::String company = project.companyName.isEmpty() ? "MyCompany" : project.companyName;
    
    code << "cmake_minimum_required(VERSION 3.22)\n";
    code << "project(" << name << " VERSION 1.0.0)\n\n";
    code << "set(CMAKE_CXX_STANDARD 17)\n";
    code << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n\n";
    code << "# Add JUCE - adjust path as needed\n";
    code << "add_subdirectory(JUCE)\n\n";
    code << "juce_add_plugin(" << name << "\n";
    code << "    COMPANY_NAME \"" << company << "\"\n";
    code << "    PLUGIN_MANUFACTURER_CODE Manu\n";
    code << "    PLUGIN_CODE Plug\n";
    code << "    FORMATS VST3 AU Standalone\n";
    code << "    PRODUCT_NAME \"" << name << "\")\n\n";
    code << "target_sources(" << name << " PRIVATE\n";
    code << "    Source/PluginProcessor.cpp\n";
    code << "    Source/PluginEditor.cpp\n";
    code << "    Source/PresetManager.cpp)\n\n";
    code << "target_compile_definitions(" << name << " PUBLIC\n";
    code << "    JUCE_WEB_BROWSER=0\n";
    code << "    JUCE_USE_CURL=0\n";
    code << "    JUCE_VST3_CAN_REPLACE_VST2=0)\n\n";
    code << "target_link_libraries(" << name << " PRIVATE\n";
    code << "    juce::juce_audio_utils\n";
    code << "    juce::juce_recommended_config_flags\n";
    code << "    juce::juce_recommended_lto_flags\n";
    code << "    juce::juce_recommended_warning_flags)\n\n";
    code << "# Add binary resources (background image)\n";
    code << "juce_add_binary_data(" << name << "Data SOURCES\n";
    code << "    Resources/background.png)\n\n";
    code << "target_link_libraries(" << name << " PRIVATE " << name << "Data)\n";
    
    return code;
}

juce::String CodeExporter::generateCustomLookAndFeel(const ProjectData& project) {
    juce::String code;
    
    // Get colors from first knob if available
    juce::Colour outer(0xff3a3a4a);
    juce::Colour inner(0xff2a2a3a);
    juce::Colour indicator(0xff7ac0a0);
    
    for (const auto& ctrl : project.controls) {
        if (ctrl.type == ControlType::Knob) {
            outer = ctrl.knobOuterColour;
            inner = ctrl.knobInnerColour;
            indicator = ctrl.knobIndicatorColour;
            break;
        }
    }
    
    code << "#pragma once\n";
    code << "#include <JuceHeader.h>\n\n";
    code << "class CustomLookAndFeel : public juce::LookAndFeel_V4 {\n";
    code << "public:\n";
    code << "    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,\n";
    code << "                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,\n";
    code << "                          juce::Slider& slider) override {\n";
    code << "        auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(10);\n";
    code << "        auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;\n";
    code << "        auto centreX = bounds.getCentreX();\n";
    code << "        auto centreY = bounds.getCentreY();\n";
    code << "        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);\n\n";
    code << "        // Outer ring\n";
    code << "        g.setColour(juce::Colour(" << colourToHex(outer) << "));\n";
    code << "        g.fillEllipse(centreX - radius, centreY - radius, radius * 2, radius * 2);\n\n";
    code << "        // Inner circle\n";
    code << "        g.setColour(juce::Colour(" << colourToHex(inner) << "));\n";
    code << "        g.fillEllipse(centreX - radius * 0.8f, centreY - radius * 0.8f, radius * 1.6f, radius * 1.6f);\n\n";
    code << "        // Indicator line\n";
    code << "        juce::Path p;\n";
    code << "        auto lineW = radius * 0.1f;\n";
    code << "        auto lineLen = radius * 0.5f;\n";
    code << "        p.addRectangle(-lineW * 0.5f, -radius * 0.7f, lineW, lineLen);\n";
    code << "        p.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));\n";
    code << "        g.setColour(juce::Colour(" << colourToHex(indicator) << "));\n";
    code << "        g.fillPath(p);\n";
    code << "    }\n";
    code << "};\n";
    
    return code;
}

bool CodeExporter::exportFullProject(const ProjectData& project, const juce::File& folder) {
    juce::String name = project.pluginName.isEmpty() ? "MyPlugin" : project.pluginName;
    
    // Create project folder
    auto projectFolder = folder.getChildFile(name);
    projectFolder.createDirectory();
    
    // Create Source folder
    auto sourceFolder = projectFolder.getChildFile("Source");
    sourceFolder.createDirectory();
    
    // Create Resources folder
    auto resourcesFolder = projectFolder.getChildFile("Resources");
    resourcesFolder.createDirectory();
    
    bool success = true;
    
    // Generate all source files
    success &= sourceFolder.getChildFile("PluginProcessor.h").replaceWithText(generatePluginProcessorH(project));
    success &= sourceFolder.getChildFile("PluginProcessor.cpp").replaceWithText(generatePluginProcessorCpp(project));
    success &= sourceFolder.getChildFile("PluginEditor.h").replaceWithText(generatePluginEditorH(project));
    success &= sourceFolder.getChildFile("PluginEditor.cpp").replaceWithText(generatePluginEditorCpp(project));
    success &= sourceFolder.getChildFile("CustomLookAndFeel.h").replaceWithText(generateCustomLookAndFeel(project));

    // Copy PresetManager files directly from VST Designer source
    juce::File vstDesignerSource("/Users/jade/CascadeProjects/VSTDesigner/Source");
    juce::File presetManagerH = vstDesignerSource.getChildFile("PresetManager.h");
    juce::File presetManagerCpp = vstDesignerSource.getChildFile("PresetManager.cpp");

    if (presetManagerH.existsAsFile() && presetManagerCpp.existsAsFile()) {
        success &= presetManagerH.copyFileTo(sourceFolder.getChildFile("PresetManager.h"));
        success &= presetManagerCpp.copyFileTo(sourceFolder.getChildFile("PresetManager.cpp"));
    }
    
    // Generate CMakeLists.txt
    success &= projectFolder.getChildFile("CMakeLists.txt").replaceWithText(generateCMakeLists(project));
    
    // Copy background image if exists
    if (project.backgroundImagePath.isNotEmpty()) {
        juce::File bgFile(project.backgroundImagePath);
        if (bgFile.existsAsFile()) {
            bgFile.copyFileTo(resourcesFolder.getChildFile("background.png"));
        }
    }
    
    // Create a placeholder background if none exists
    if (!resourcesFolder.getChildFile("background.png").existsAsFile()) {
        // Create a simple placeholder image
        juce::Image placeholder(juce::Image::RGB, project.canvasWidth, project.canvasHeight, true);
        juce::Graphics g(placeholder);
        g.fillAll(project.canvasBackgroundColour);
        
        juce::PNGImageFormat png;
        juce::FileOutputStream stream(resourcesFolder.getChildFile("background.png"));
        if (stream.openedOk())
            png.writeImageToStream(placeholder, stream);
    }
    
    // Create README
    juce::String readme;
    readme << "# " << name << "\n\n";
    readme << "Generated by VSTDesigner\n\n";
    readme << "## Building\n\n";
    readme << "1. Clone JUCE into this folder:\n";
    readme << "   ```\n";
    readme << "   git clone https://github.com/juce-framework/JUCE.git\n";
    readme << "   ```\n\n";
    readme << "2. Build with CMake:\n";
    readme << "   ```\n";
    readme << "   mkdir build && cd build\n";
    readme << "   cmake ..\n";
    readme << "   cmake --build . --config Release\n";
    readme << "   ```\n\n";
    readme << "## Features\n\n";
    readme << "- **Preset System**: Save, load, and favorite presets\n";
    readme << "  - Presets stored in: `~/Library/Application Support/VSTDesigner/Presets/" << name << "/`\n";
    readme << "  - Built-in presets: Init, Clean, Warm\n";
    readme << "  - Click arrows to cycle through presets\n";
    readme << "  - Click heart to favorite/unfavorite\n";
    readme << "  - Click save icon to save current state\n\n";

    readme << "## Parameters\n\n";

    for (const auto& ctrl : project.controls) {
        if (ctrl.type == ControlType::Knob ||
            ctrl.type == ControlType::HorizontalSlider ||
            ctrl.type == ControlType::VerticalSlider ||
            ctrl.type == ControlType::ToggleButton) {
            readme << "- **" << ctrl.parameterName << "**: " << ctrl.labelText << "\n";
        }
    }
    
    success &= projectFolder.getChildFile("README.md").replaceWithText(readme);
    
    return success;
}

juce::String CodeExporter::generatePluginEditorCode(const ProjectData& project) {
    juce::String code;
    
    code << "#include \"PluginEditor.h\"\n\n";
    code << "ChaoticReverbAudioProcessorEditor::ChaoticReverbAudioProcessorEditor(ChaoticReverbAudioProcessor& p)\n";
    code << "    : AudioProcessorEditor(&p), audioProcessor(p)\n";
    code << "{\n";
    code << "    setSize(" << project.canvasWidth << ", " << project.canvasHeight << ");\n\n";
    
    // Generate knob setup code for each control
    for (const auto& ctrl : project.controls) {
        if (ctrl.type == ControlType::Knob || 
            ctrl.type == ControlType::HorizontalSlider ||
            ctrl.type == ControlType::VerticalSlider) {
            
            juce::String paramName = ctrl.labelText.toLowerCase().replaceCharacter(' ', '_');
            if (paramName.isEmpty()) paramName = ctrl.id;
            
            code << "    // " << ctrl.labelText << "\n";
            code << "    " << ctrl.id << ".setSliderStyle(juce::Slider::";
            code << getSliderStyleName(ctrl.type) << ");\n";
            code << "    " << ctrl.id << ".setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 15);\n";
            code << "    " << ctrl.id << ".setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(" 
                 << colourToHex(ctrl.knobIndicatorColour) << "));\n";
            code << "    " << ctrl.id << ".setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(" 
                 << colourToHex(ctrl.knobOuterColour) << "));\n";
            code << "    addAndMakeVisible(" << ctrl.id << ");\n\n";
        }
    }
    
    code << "}\n\n";
    
    code << "ChaoticReverbAudioProcessorEditor::~ChaoticReverbAudioProcessorEditor() {}\n\n";
    
    // Paint method
    code << "void ChaoticReverbAudioProcessorEditor::paint(juce::Graphics& g)\n";
    code << "{\n";
    code << "    g.fillAll(juce::Colour(" << colourToHex(project.canvasBackgroundColour) << "));\n";
    code << "}\n\n";
    
    // Resized method
    code << "void ChaoticReverbAudioProcessorEditor::resized()\n";
    code << "{\n";
    
    for (const auto& ctrl : project.controls) {
        code << "    " << ctrl.id << ".setBounds(" 
             << ctrl.bounds.getX() << ", " 
             << ctrl.bounds.getY() << ", "
             << ctrl.bounds.getWidth() << ", " 
             << ctrl.bounds.getHeight() << ");\n";
    }
    
    code << "}\n";
    
    return code;
}
