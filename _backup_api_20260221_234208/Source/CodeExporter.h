#pragma once
#include <JuceHeader.h>
#include "ProjectData.h"

class CodeExporter
{
public:
    static juce::String generatePluginEditorH(const ProjectData& project);
    static juce::String generatePluginEditorCpp(const ProjectData& project);
    static juce::String generatePluginProcessorH(const ProjectData& project);
    static juce::String generatePluginProcessorCpp(const ProjectData& project);
    static juce::String generateCMakeLists(const ProjectData& project);
    static juce::String generateCustomLookAndFeel(const ProjectData& project);

    static bool exportToFolder(const ProjectData& project, const juce::File& folder);
    static bool exportFullProject(const ProjectData& project, const juce::File& folder);

    // We will implement real API later. For now this exists so your UI can call it without breaking builds.
    static bool exportWithAI(const ProjectData& project,
                             const juce::File& folder,
                             const juce::String& concept,
                             const juce::String& apiKey);

    // Legacy helper used by your current MainComponent.cpp
    juce::String generatePluginEditorCode(const ProjectData& project);

private:
    static juce::String getControlTypeName(ControlType type);
    static juce::String getSliderStyleName(ControlType type);
    static juce::String colourToHex(juce::Colour c);
};
