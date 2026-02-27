#pragma once
#include "ProjectData.h"
#include <JuceHeader.h>

// Holds the AI-generated DSP plan for a plugin
struct AIDSPPlan {
  struct ParameterMapping {
    juce::String controlId;     // matches control ID from canvas
    juce::String parameterName; // e.g. "drive", "cutoff"
    juce::String displayName;   // e.g. "Drive", "Filter Cutoff"
    float defaultValue = 0.5f;
    float minValue = 0.0f;
    float maxValue = 1.0f;
    juce::String dspRole; // e.g. "reverb_size", "filter_cutoff", "drive"
  };

  juce::String pluginType;        // e.g. "reverb", "saturation", "delay"
  juce::String pluginDescription; // e.g. "Dark lo-fi reverb with shimmer"
  juce::String processBlockCode;  // complete DSP processBlock body
  juce::String prepareToPlayCode; // complete prepareToPlay body
  juce::String memberVariables;   // any extra member variables needed
  std::vector<ParameterMapping> mappings;
  bool success = false;
  juce::String errorMessage;
  juce::String customHeaderCode;
  juce::String customCppCode;
};

class CodeExporter {
public:
  // ── AI-powered export (calls Anthropic API) ──────────────────────────
  // Call this when user hits Export with a concept prompt like
  // "warm tape saturation with drive and tone controls"
  static AIDSPPlan generateDSPPlanFromAI(const ProjectData &project,
                                         const juce::String &userConcept,
                                         const juce::String &apiKey);

  // Full AI-powered project export — calls API then writes all files
  static bool exportWithAI(const ProjectData &project,
                           const juce::String &userConcept,
                           const juce::String &apiKey,
                           const juce::File &outputFolder,
                           juce::String &errorOut);

  // ── Standard code generation ─────────────────────────────────────────
  static juce::String generatePluginEditorH(const ProjectData &project);
  static juce::String generatePluginEditorCpp(const ProjectData &project);
  static juce::String generatePluginProcessorH(const ProjectData &project,
                                               const AIDSPPlan &plan = {});
  static juce::String generatePluginProcessorCpp(const ProjectData &project,
                                                 const AIDSPPlan &plan = {});
  static juce::String generateCMakeLists(const ProjectData &project);
  static juce::String generateCustomLookAndFeel(const ProjectData &project);
  static juce::String generatePresetManagerH();
  static juce::String generatePresetManagerCpp();
  static bool exportToFolder(const ProjectData &project,
                             const juce::File &folder);
  static bool exportFullProject(const ProjectData &project,
                                const juce::File &folder);
  juce::String generatePluginEditorCode(const ProjectData &project);

  // ── API key storage (saved to app preferences) ───────────────────────
  static void saveApiKey(const juce::String &key);
  static juce::String loadApiKey();

private:
  static juce::String getControlTypeName(ControlType type);
  static juce::String getSliderStyleName(ControlType type);
  static juce::String colourToHex(juce::Colour c);
  static juce::String buildAPIPrompt(const ProjectData &project,
                                     const juce::String &userConcept);
  static AIDSPPlan parseAPIResponse(const juce::String &jsonResponse);
};
