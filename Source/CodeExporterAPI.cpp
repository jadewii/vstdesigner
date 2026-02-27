#include "CodeExporter.h"
#include <juce_core/juce_core.h>

void CodeExporter::saveApiKey(const juce::String &key) {
  juce::PropertiesFile::Options opts;
  opts.applicationName = "VSTDesigner";
  opts.filenameSuffix = ".settings";
  opts.osxLibrarySubFolder = "Application Support";
  juce::ApplicationProperties props;
  props.setStorageParameters(opts);
  if (auto *p = props.getUserSettings())
    p->setValue("anthropic_api_key", key);
}

juce::String CodeExporter::loadApiKey() {
  juce::PropertiesFile::Options opts;
  opts.applicationName = "VSTDesigner";
  opts.filenameSuffix = ".settings";
  opts.osxLibrarySubFolder = "Application Support";
  juce::ApplicationProperties props;
  props.setStorageParameters(opts);
  if (auto *p = props.getUserSettings())
    return p->getValue("anthropic_api_key", "");
  return {};
}

juce::String CodeExporter::buildAPIPrompt(const ProjectData &project,
                                          const juce::String &userConcept) {
  juce::String prompt;
  prompt << "You are an elite audio DSP engineer and JUCE C++ developer "
            "building a state-of-the-art effect plugin.\n\n";
  prompt << "The user wants: \"" << userConcept << "\"\n\n";
  prompt << "The user has designed a UI with the following controls:\n";

  // First pass: group by type for better context
  juce::StringArray floatParams;
  juce::StringArray boolParams;

  for (const auto &ctrl : project.controls) {
    juce::String label = ctrl.labelText;
    juce::String safeId = label.toLowerCase().replaceCharacters(" -", "__");

    if (ctrl.type == ControlType::Knob ||
        ctrl.type == ControlType::HorizontalSlider ||
        ctrl.type == ControlType::VerticalSlider) {
      floatParams.add("- ID: " + safeId +
                      " (Float: 0.0 to 1.0) | Label: " + label);
    } else if (ctrl.type == ControlType::ToggleButton) {
      boolParams.add("- ID: " + safeId + " (Bool) | Label: " + label);
    }
  }

  if (floatParams.size() > 0) {
    prompt << "\nFloat Parameters (range 0.0 to 1.0 expected in DSP):\n";
    prompt << floatParams.joinIntoString("\n") << "\n";
  }

  if (boolParams.size() > 0) {
    prompt << "\nBoolean Toggle Parameters:\n";
    prompt << boolParams.joinIntoString("\n") << "\n";
  }

  prompt << "\nYOUR MISSION:\n";
  prompt << "Write the complete, compiling `PluginProcessor.h` and "
            "`PluginProcessor.cpp` for this plugin.\n";
  prompt << "Write professional, artifact-free DSP (use juce::dsp modules "
            "where applicable, proper smoothing, etc).\n";
  prompt << "ALL of the above parameters MUST be declared and used "
            "appropriately in the DSP.\n\n";

  prompt << "CRITICAL RULES:\n";
  prompt << "1. Return EXACTLY TWO markdown code blocks.\n";
  prompt << "2. Start the first block with: ```cpp\n///PluginProcessor.h\n";
  prompt << "3. Start the second block with: ```cpp\n///PluginProcessor.cpp\n";
  prompt << "4. Do NOT use `apvts` in your code! I will handle the UI linkage "
            "elsewhere. Instead, declare standard `std::atomic<float>*` "
            "members in the header for every parameter, e.g. "
            "`std::atomic<float>* timeParam = nullptr;`\n";
  prompt << "5. Initialize them in the constructor if you need to, but assume "
            "my framework connects them to the real parameters later.\n";
  prompt << "6. DO NOT write `createParameterLayout()` or "
            "`juce::AudioProcessorValueTreeState`.\n";
  prompt << "7. Just focus purely on the DSP logic. Use standard JUCE plugin "
            "boilerplate for everything else.\n";
  prompt << "8. Make sure to actually declare the class name matching the base "
            "boilerplate, let's call it `AIGeneratedAudioProcessor`.\n";

  return prompt;
}

AIDSPPlan CodeExporter::generateDSPPlanFromAI(const ProjectData &project,
                                              const juce::String &userConcept,
                                              const juce::String &apiKey) {
  AIDSPPlan plan;
  if (apiKey.isEmpty()) {
    plan.errorMessage = "No API key.";
    return plan;
  }

  juce::String prompt = buildAPIPrompt(project, userConcept);

  // Build JSON body manually to avoid DynamicObject issues
  juce::String body;
  body << "{\"model\":\"claude-sonnet-4-6\",\"max_tokens\":8192,"
          "\"messages\":[{\"role\":\"user\",\"content\":\"";
  // Escape the prompt for JSON
  juce::String escaped =
      prompt.replace("\\", "\\\\").replace("\"", "\\\"").replace("\n", "\\n");
  body << escaped << "\"}]}";

  juce::URL url("https://api.anthropic.com/v1/messages");
  juce::String headers =
      "x-api-key: " + apiKey +
      "\nanthropic-version: 2023-06-01\ncontent-type: application/json";

  auto opts =
      juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inPostData)
          .withExtraHeaders(headers);
  auto stream = url.withPOSTData(body).createInputStream(opts);

  if (!stream) {
    plan.errorMessage = "Failed to connect to API.";
    return plan;
  }

  juce::String response = stream->readEntireStreamAsString();
  juce::File(juce::File::getSpecialLocation(juce::File::userDesktopDirectory)
                 .getChildFile("claude_response.txt"))
      .replaceWithText(response);
  return parseAPIResponse(response);
}

AIDSPPlan CodeExporter::parseAPIResponse(const juce::String &jsonText) {
  AIDSPPlan plan;
  juce::var parsed;
  if (juce::JSON::parse(jsonText, parsed).failed()) {
    plan.errorMessage = "Failed to parse API response.";
    return plan;
  }
  auto *obj = parsed.getDynamicObject();
  if (!obj) {
    plan.errorMessage = "Invalid response.";
    return plan;
  }

  // Extract Claude's text content
  auto content = obj->getProperty("content");
  juce::String jsonContent;
  if (content.isArray() && content.getArray()->size() > 0) {
    if (auto *c = (*content.getArray())[0].getDynamicObject())
      jsonContent = c->getProperty("text").toString();
  }
  if (jsonContent.isEmpty()) {
    auto err = obj->getProperty("error");
    if (auto *e = err.getDynamicObject())
      plan.errorMessage = e->getProperty("message").toString();
    else
      plan.errorMessage = "Empty response from API.";
    return plan;
  }

  // Extract block 1 (PluginProcessor.h)
  int hStart = jsonContent.indexOf("///PluginProcessor.h");
  if (hStart == -1)
    hStart = jsonContent.indexOf("PluginProcessor.h");

  // Extract block 2 (PluginProcessor.cpp)
  int cppStart = jsonContent.indexOf("///PluginProcessor.cpp");
  if (cppStart == -1)
    cppStart = jsonContent.indexOf("PluginProcessor.cpp");

  if (hStart != -1 && cppStart != -1) {
    // Find the ends of the markdown blocks
    int hContentStart = jsonContent.indexOfChar(hStart, '\n') + 1;
    int hContentEnd = jsonContent.indexOf(hContentStart, "```");
    if (hContentEnd == -1)
      hContentEnd = cppStart;

    int cppContentStart = jsonContent.indexOfChar(cppStart, '\n') + 1;
    int cppContentEnd = jsonContent.indexOf(cppContentStart, "```");
    if (cppContentEnd == -1)
      cppContentEnd = jsonContent.length();

    plan.customHeaderCode =
        jsonContent.substring(hContentStart, hContentEnd).trim();
    plan.customCppCode =
        jsonContent.substring(cppContentStart, cppContentEnd).trim();
    plan.success =
        !plan.customHeaderCode.isEmpty() && !plan.customCppCode.isEmpty();
  } else {
    plan.errorMessage = "Could not find ///PluginProcessor.h and "
                        "///PluginProcessor.cpp blocks in Claude's response.";
  }

  return plan;
}

bool CodeExporter::exportWithAI(const ProjectData &project,
                                const juce::String &userConcept,
                                const juce::String &apiKey,
                                const juce::File &outputFolder,
                                juce::String &errorOut) {
  auto plan = generateDSPPlanFromAI(project, userConcept, apiKey);
  if (!plan.success) {
    errorOut = plan.errorMessage;
    return false;
  }

  ProjectData updated = project;
  for (auto &ctrl : updated.controls)
    for (const auto &m : plan.mappings)
      if (m.controlId == ctrl.id) {
        ctrl.parameterName = m.parameterName;
        ctrl.labelText = m.displayName;
        break;
      }
  if (updated.pluginName.isEmpty())
    updated.pluginName = "MyPlugin";

  auto projectFolder = outputFolder.getChildFile(updated.pluginName);
  auto sourceFolder = projectFolder.getChildFile("Source");
  auto resourcesFolder = projectFolder.getChildFile("Resources");
  projectFolder.createDirectory();
  sourceFolder.createDirectory();
  resourcesFolder.createDirectory();

  bool ok = true;
  ok &= sourceFolder.getChildFile("PluginProcessor.h")
            .replaceWithText(generatePluginProcessorH(updated, plan));
  ok &= sourceFolder.getChildFile("PluginProcessor.cpp")
            .replaceWithText(generatePluginProcessorCpp(updated, plan));
  ok &= sourceFolder.getChildFile("PluginEditor.h")
            .replaceWithText(generatePluginEditorH(updated));
  ok &= sourceFolder.getChildFile("PluginEditor.cpp")
            .replaceWithText(generatePluginEditorCpp(updated));
  ok &= sourceFolder.getChildFile("CustomLookAndFeel.h")
            .replaceWithText(generateCustomLookAndFeel(updated));
  ok &= projectFolder.getChildFile("CMakeLists.txt")
            .replaceWithText(generateCMakeLists(updated));

  if (project.backgroundImagePath.isNotEmpty()) {
    juce::File bg(project.backgroundImagePath);
    if (bg.existsAsFile())
      bg.copyFileTo(resourcesFolder.getChildFile("background.png"));
  }

  juce::String buildSh;
  buildSh << "#!/bin/bash\ncd \"$(dirname \"$0\")\"\n";
  buildSh << "git clone https://github.com/juce-framework/JUCE.git 2>/dev/null "
             "|| true\n";
  buildSh
      << "mkdir -p build && cd build\ncmake .. -DCMAKE_BUILD_TYPE=Release\n";
  buildSh << "cmake --build . --config Release\necho 'Done!'\n";
  auto bs = projectFolder.getChildFile("build.sh");
  ok &= bs.replaceWithText(buildSh);
  bs.setExecutePermission(true);

  if (!ok)
    errorOut = "Failed to write some files.";
  return ok;
}
