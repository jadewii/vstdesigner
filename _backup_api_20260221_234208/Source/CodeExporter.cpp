#include "CodeExporter.h"

static bool writeTextFile(const juce::File& f, const juce::String& text)
{
    f.getParentDirectory().createDirectory();
    return f.replaceWithText(text);
}

juce::String CodeExporter::getControlTypeName(ControlType type)
{
    switch (type)
    {
        case ControlType::Knob:             return "Slider";
        case ControlType::HorizontalSlider: return "Slider";
        case ControlType::VerticalSlider:   return "Slider";
        case ControlType::ToggleButton:     return "ToggleButton";
        case ControlType::TextButton:       return "TextButton";
        case ControlType::Label:            return "Label";
        case ControlType::PresetMenu:       return "ComboBox";
        default:                            return "Component";
    }
}

juce::String CodeExporter::getSliderStyleName(ControlType type)
{
    switch (type)
    {
        case ControlType::Knob:             return "RotaryHorizontalVerticalDrag";
        case ControlType::HorizontalSlider: return "LinearHorizontal";
        case ControlType::VerticalSlider:   return "LinearVertical";
        default:                            return "LinearHorizontal";
    }
}

juce::String CodeExporter::colourToHex(juce::Colour c)
{
    return c.toDisplayString(true);
}

juce::String CodeExporter::generatePluginEditorH(const ProjectData& project)
{
    const juce::String n = project.pluginName.isNotEmpty() ? project.pluginName : "MyPlugin";

    juce::String code;
    code << "#pragma once\n"
         << "#include <JuceHeader.h>\n"
         << "#include \"PluginProcessor.h\"\n\n"
         << "class " << n << "AudioProcessorEditor : public juce::AudioProcessorEditor\n"
         << "{\n"
         << "public:\n"
         << "    explicit " << n << "AudioProcessorEditor (" << n << "AudioProcessor&);\n"
         << "    ~" << n << "AudioProcessorEditor() override;\n\n"
         << "    void paint (juce::Graphics&) override;\n"
         << "    void resized() override;\n\n"
         << "private:\n"
         << "    " << n << "AudioProcessor& processor;\n"
         << "    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (" << n << "AudioProcessorEditor)\n"
         << "};\n";
    return code;
}

juce::String CodeExporter::generatePluginEditorCpp(const ProjectData& project)
{
    const juce::String n = project.pluginName.isNotEmpty() ? project.pluginName : "MyPlugin";

    juce::String code;
    code << "#include \"PluginEditor.h\"\n\n"
         << n << "AudioProcessorEditor::" << n << "AudioProcessorEditor (" << n << "AudioProcessor& p)\n"
         << "    : AudioProcessorEditor (&p), processor (p)\n"
         << "{\n"
         << "    setSize (" << juce::String(project.canvasWidth) << ", " << juce::String(project.canvasHeight) << ");\n"
         << "}\n\n"
         << n << "AudioProcessorEditor::~" << n << "AudioProcessorEditor() {}\n\n"
         << "void " << n << "AudioProcessorEditor::paint (juce::Graphics& g)\n"
         << "{\n"
         << "    g.fillAll (juce::Colours::black);\n"
         << "    g.setColour (juce::Colours::white);\n"
         << "    g.setFont (16.0f);\n"
         << "    g.drawFittedText (\"" << n << "\", getLocalBounds(), juce::Justification::centredTop, 1);\n"
         << "}\n\n"
         << "void " << n << "AudioProcessorEditor::resized() {}\n";
    return code;
}

juce::String CodeExporter::generatePluginProcessorH(const ProjectData& project)
{
    const juce::String n = project.pluginName.isNotEmpty() ? project.pluginName : "MyPlugin";

    juce::String code;
    code << "#pragma once\n"
         << "#include <JuceHeader.h>\n\n"
         << "class " << n << "AudioProcessor : public juce::AudioProcessor\n"
         << "{\n"
         << "public:\n"
         << "    " << n << "AudioProcessor();\n"
         << "    ~" << n << "AudioProcessor() override;\n\n"
         << "    void prepareToPlay (double sampleRate, int samplesPerBlock) override;\n"
         << "    void releaseResources() override;\n"
         << "    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;\n\n"
         << "    juce::AudioProcessorEditor* createEditor() override;\n"
         << "    bool hasEditor() const override;\n\n"
         << "    const juce::String getName() const override;\n"
         << "    bool acceptsMidi() const override;\n"
         << "    bool producesMidi() const override;\n"
         << "    bool isMidiEffect() const override;\n"
         << "    double getTailLengthSeconds() const override;\n\n"
         << "    int getNumPrograms() override;\n"
         << "    int getCurrentProgram() override;\n"
         << "    void setCurrentProgram (int index) override;\n"
         << "    const juce::String getProgramName (int index) override;\n"
         << "    void changeProgramName (int index, const juce::String& newName) override;\n\n"
         << "    void getStateInformation (juce::MemoryBlock& destData) override;\n"
         << "    void setStateInformation (const void* data, int sizeInBytes) override;\n\n"
         << "    juce::AudioProcessorValueTreeState apvts;\n\n"
         << "private:\n"
         << "    static juce::AudioProcessorValueTreeState::ParameterLayout createParams();\n"
         << "    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (" << n << "AudioProcessor)\n"
         << "};\n";
    return code;
}

juce::String CodeExporter::generatePluginProcessorCpp(const ProjectData& project)
{
    const juce::String n = project.pluginName.isNotEmpty() ? project.pluginName : "MyPlugin";

    juce::String code;
    code << "#include \"PluginProcessor.h\"\n"
         << "#include \"PluginEditor.h\"\n\n"
         << "juce::AudioProcessorValueTreeState::ParameterLayout " << n << "AudioProcessor::createParams()\n"
         << "{\n"
         << "    juce::AudioProcessorValueTreeState::ParameterLayout layout;\n"
         << "    layout.add (std::make_unique<juce::AudioParameterFloat>(\"mix\", \"Mix\", 0.0f, 1.0f, 1.0f));\n"
         << "    return layout;\n"
         << "}\n\n"
         << n << "AudioProcessor::" << n << "AudioProcessor()\n"
         << "    : AudioProcessor (BusesProperties().withInput  (\"Input\",  juce::AudioChannelSet::stereo(), true)\n"
         << "                                      .withOutput (\"Output\", juce::AudioChannelSet::stereo(), true))\n"
         << "    , apvts (*this, nullptr, \"PARAMS\", createParams())\n"
         << "{\n"
         << "}\n\n"
         << n << "AudioProcessor::~" << n << "AudioProcessor() {}\n\n"
         << "const juce::String " << n << "AudioProcessor::getName() const { return \"" << n << "\"; }\n"
         << "bool " << n << "AudioProcessor::acceptsMidi() const { return false; }\n"
         << "bool " << n << "AudioProcessor::producesMidi() const { return false; }\n"
         << "bool " << n << "AudioProcessor::isMidiEffect() const { return false; }\n"
         << "double " << n << "AudioProcessor::getTailLengthSeconds() const { return 0.0; }\n\n"
         << "int " << n << "AudioProcessor::getNumPrograms() { return 1; }\n"
         << "int " << n << "AudioProcessor::getCurrentProgram() { return 0; }\n"
         << "void " << n << "AudioProcessor::setCurrentProgram (int) {}\n"
         << "const juce::String " << n << "AudioProcessor::getProgramName (int) { return {}; }\n"
         << "void " << n << "AudioProcessor::changeProgramName (int, const juce::String&) {}\n\n"
         << "void " << n << "AudioProcessor::prepareToPlay (double, int) {}\n"
         << "void " << n << "AudioProcessor::releaseResources() {}\n\n"
         << "void " << n << "AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)\n"
         << "{\n"
         << "    juce::ScopedNoDenormals noDenormals;\n"
         << "    auto totalNumInputChannels  = getTotalNumInputChannels();\n"
         << "    auto totalNumOutputChannels = getTotalNumOutputChannels();\n"
         << "    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)\n"
         << "        buffer.clear (i, 0, buffer.getNumSamples());\n"
         << "    const float mix = apvts.getRawParameterValue(\"mix\")->load();\n"
         << "    buffer.applyGain (mix);\n"
         << "}\n\n"
         << "bool " << n << "AudioProcessor::hasEditor() const { return true; }\n"
         << "juce::AudioProcessorEditor* " << n << "AudioProcessor::createEditor() { return new " << n << "AudioProcessorEditor (*this); }\n\n"
         << "void " << n << "AudioProcessor::getStateInformation (juce::MemoryBlock& destData)\n"
         << "{\n"
         << "    auto state = apvts.copyState();\n"
         << "    std::unique_ptr<juce::XmlElement> xml (state.createXml());\n"
         << "    copyXmlToBinary (*xml, destData);\n"
         << "}\n\n"
         << "void " << n << "AudioProcessor::setStateInformation (const void* data, int sizeInBytes)\n"
         << "{\n"
         << "    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));\n"
         << "    if (xml && xml->hasTagName (apvts.state.getType()))\n"
         << "        apvts.replaceState (juce::ValueTree::fromXml (*xml));\n"
         << "}\n\n"
         << "juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new " << n << "AudioProcessor(); }\n";
    return code;
}

juce::String CodeExporter::generateCMakeLists(const ProjectData& project)
{
    const juce::String n = project.pluginName.isNotEmpty() ? project.pluginName : "MyPlugin";

    juce::String code;
    code << "cmake_minimum_required(VERSION 3.22)\n"
         << "project(" << n << " VERSION 0.1.0)\n\n"
         << "set(CMAKE_CXX_STANDARD 17)\n"
         << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n\n"
         << "set(JUCE_PATH \"../JUCE\" CACHE PATH \"Path to JUCE\")\n"
         << "add_subdirectory(${JUCE_PATH} JUCE)\n\n"
         << "juce_add_plugin(" << n << "\n"
         << "    COMPANY_NAME \"Jade Audio\"\n"
         << "    IS_SYNTH FALSE\n"
         << "    NEEDS_MIDI_INPUT FALSE\n"
         << "    NEEDS_MIDI_OUTPUT FALSE\n"
         << "    IS_MIDI_EFFECT FALSE\n"
         << "    COPY_PLUGIN_AFTER_BUILD TRUE\n"
         << "    FORMATS VST3 AU Standalone\n"
         << "    PRODUCT_NAME \"" << n << "\"\n"
         << ")\n\n"
         << "target_sources(" << n << " PRIVATE\n"
         << "    Source/PluginProcessor.cpp\n"
         << "    Source/PluginProcessor.h\n"
         << "    Source/PluginEditor.cpp\n"
         << "    Source/PluginEditor.h\n"
         << ")\n\n"
         << "target_link_libraries(" << n << " PRIVATE\n"
         << "    juce::juce_audio_utils\n"
         << "    juce::juce_dsp\n"
         << "    juce::juce_recommended_config_flags\n"
         << "    juce::juce_recommended_lto_flags\n"
         << "    juce::juce_recommended_warning_flags\n"
         << ")\n";
    return code;
}

juce::String CodeExporter::generateCustomLookAndFeel(const ProjectData&)
{
    return juce::String();
}

bool CodeExporter::exportToFolder(const ProjectData& project, const juce::File& folder)
{
    const juce::String pluginName = project.pluginName.isNotEmpty() ? project.pluginName : "MyPlugin";
    auto root = folder.getChildFile(pluginName);
    auto src  = root.getChildFile("Source");

    if (!root.createDirectory())
        return false;

    return
        writeTextFile(src.getChildFile("PluginEditor.h"),      generatePluginEditorH(project)) &&
        writeTextFile(src.getChildFile("PluginEditor.cpp"),    generatePluginEditorCpp(project)) &&
        writeTextFile(src.getChildFile("PluginProcessor.h"),   generatePluginProcessorH(project)) &&
        writeTextFile(src.getChildFile("PluginProcessor.cpp"), generatePluginProcessorCpp(project)) &&
        writeTextFile(root.getChildFile("CMakeLists.txt"),     generateCMakeLists(project));
}

bool CodeExporter::exportFullProject(const ProjectData& project, const juce::File& folder)
{
    return exportToFolder(project, folder);
}

bool CodeExporter::exportWithAI(const ProjectData& project,
                               const juce::File& folder,
                               const juce::String& concept,
                               const juce::String& apiKey)
{
    juce::ignoreUnused(concept, apiKey);
    return exportFullProject(project, folder);
}

juce::String CodeExporter::generatePluginEditorCode(const ProjectData& project)
{
    return generatePluginEditorCpp(project);
}
