#include "CodeExporter.h"
#include <juce_core/juce_core.h>

void CodeExporter::saveApiKey(const juce::String& key) {
    juce::PropertiesFile::Options opts;
    opts.applicationName = "VSTDesigner";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    juce::ApplicationProperties props;
    props.setStorageParameters(opts);
    if (auto* p = props.getUserSettings())
        p->setValue("anthropic_api_key", key);
}

juce::String CodeExporter::loadApiKey() {
    juce::PropertiesFile::Options opts;
    opts.applicationName = "VSTDesigner";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    juce::ApplicationProperties props;
    props.setStorageParameters(opts);
    if (auto* p = props.getUserSettings())
        return p->getValue("anthropic_api_key", "");
    return {};
}

juce::String CodeExporter::buildAPIPrompt(const ProjectData& project, const juce::String& userConcept) {
    juce::String prompt;
    prompt << "You are an expert audio DSP engineer and JUCE C++ developer.\n\n";
    prompt << "The user has designed a plugin UI with these controls:\n\n";
    for (const auto& ctrl : project.controls) {
        juce::String t;
        switch (ctrl.type) {
            case ControlType::Knob: t = "Rotary Knob"; break;
            case ControlType::HorizontalSlider: t = "Horizontal Slider"; break;
            case ControlType::VerticalSlider: t = "Vertical Slider"; break;
            case ControlType::ToggleButton: t = "Toggle Button"; break;
            case ControlType::TextButton: t = "Text Button"; break;
            default: t = "Label"; break;
        }
        prompt << "- ID: " << ctrl.id << " | Type: " << t << " | Label: " << ctrl.labelText << "\n";
    }
    prompt << "\nPlugin concept: " << userConcept << "\n\n";
    prompt << "Respond ONLY with valid JSON, no markdown:\n";
    prompt << "{\n";
    prompt << "  \"pluginType\": \"reverb\",\n";
    prompt << "  \"pluginDescription\": \"description\",\n";
    prompt << "  \"memberVariables\": \"juce::dsp::Reverb reverb;\",\n";
    prompt << "  \"prepareToPlayCode\": \"reverb.setSampleRate(sampleRate);\",\n";
    prompt << "  \"processBlockCode\": \"// full processBlock body\",\n";
    prompt << "  \"mappings\": [{\"controlId\":\"ctrl1\",\"parameterName\":\"size\",\"displayName\":\"Size\",\"defaultValue\":0.5,\"minValue\":0.0,\"maxValue\":1.0,\"dspRole\":\"reverb_size\"}]\n";
    prompt << "}\n";
    prompt << "Rules: processBlockCode must be complete C++. Use apvts.getRawParameterValue(\"name\")->load(). No TODOs.";
    return prompt;
}

AIDSPPlan CodeExporter::generateDSPPlanFromAI(const ProjectData& project,
                                               const juce::String& userConcept,
                                               const juce::String& apiKey) {
    AIDSPPlan plan;
    if (apiKey.isEmpty()) { plan.errorMessage = "No API key."; return plan; }

    juce::String prompt = buildAPIPrompt(project, userConcept);

    // Build JSON body manually to avoid DynamicObject issues
    juce::String body;
    body << "{\"model\":\"claude-sonnet-4-6\",\"max_tokens\":4096,\"messages\":[{\"role\":\"user\",\"content\":\"";
    // Escape the prompt for JSON
    juce::String escaped = prompt.replace("\\", "\\\\").replace("\"", "\\\"").replace("\n", "\\n");
    body << escaped << "\"}]}";

    juce::URL url("https://api.anthropic.com/v1/messages");
    juce::String headers = "x-api-key: " + apiKey + "\nanthropic-version: 2023-06-01\ncontent-type: application/json";

        

    auto opts = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inPostData).withExtraHeaders(headers);
    auto stream = url.withPOSTData(body).createInputStream(opts);

    if (!stream) { plan.errorMessage = "Failed to connect to API."; return plan; }

    juce::String response = stream->readEntireStreamAsString();
    juce::File(juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile("claude_response.txt")).replaceWithText(response); return parseAPIResponse(response);
}

AIDSPPlan CodeExporter::parseAPIResponse(const juce::String& jsonText) {
    AIDSPPlan plan;
    juce::var parsed;
    if (juce::JSON::parse(jsonText, parsed).failed()) {
        plan.errorMessage = "Failed to parse API response."; return plan;
    }
    auto* obj = parsed.getDynamicObject();
    if (!obj) { plan.errorMessage = "Invalid response."; return plan; }

    // Extract Claude's text content
    auto content = obj->getProperty("content");
    juce::String jsonContent;
    if (content.isArray() && content.getArray()->size() > 0) {
        if (auto* c = (*content.getArray())[0].getDynamicObject())
            jsonContent = c->getProperty("text").toString();
    }
    if (jsonContent.isEmpty()) {
        auto err = obj->getProperty("error");
        if (auto* e = err.getDynamicObject())
            plan.errorMessage = e->getProperty("message").toString();
        else
            plan.errorMessage = "Empty response from API.";
        return plan;
    }

    // Strip markdown fences if present
    juce::String clean = jsonContent.trim();
    if (clean.startsWith("```"))
        clean = clean.fromFirstOccurrenceOf("\n", false, false)
                     .upToLastOccurrenceOf("```", false, false).trim();

    juce::var dsp;
    if (juce::JSON::parse(clean, dsp).failed()) {
        plan.errorMessage = "Could not parse DSP JSON from Claude."; return plan;
    }
    auto* d = dsp.getDynamicObject();
    if (!d) { plan.errorMessage = "Bad DSP format."; return plan; }

    plan.pluginType        = d->getProperty("pluginType").toString();
    plan.pluginDescription = d->getProperty("pluginDescription").toString();
    plan.memberVariables   = d->getProperty("memberVariables").toString();
    plan.prepareToPlayCode = d->getProperty("prepareToPlayCode").toString();
    plan.processBlockCode  = d->getProperty("processBlockCode").toString();

    if (auto* mappings = d->getProperty("mappings").getArray()) {
        for (auto& m : *mappings) {
            if (auto* mo = m.getDynamicObject()) {
                AIDSPPlan::ParameterMapping pm;
                pm.controlId     = mo->getProperty("controlId").toString();
                pm.parameterName = mo->getProperty("parameterName").toString();
                pm.displayName   = mo->getProperty("displayName").toString();
                pm.defaultValue  = (float)mo->getProperty("defaultValue");
                pm.minValue      = (float)mo->getProperty("minValue");
                pm.maxValue      = (float)mo->getProperty("maxValue");
                pm.dspRole       = mo->getProperty("dspRole").toString();
                plan.mappings.push_back(pm);
            }
        }
    }
    plan.success = !plan.processBlockCode.isEmpty();
    return plan;
}

bool CodeExporter::exportWithAI(const ProjectData& project,
                                 const juce::String& userConcept,
                                 const juce::String& apiKey,
                                 const juce::File& outputFolder,
                                 juce::String& errorOut) {
    auto plan = generateDSPPlanFromAI(project, userConcept, apiKey);
    if (!plan.success) { errorOut = plan.errorMessage; return false; }

    ProjectData updated = project;
    for (auto& ctrl : updated.controls)
        for (const auto& m : plan.mappings)
            if (m.controlId == ctrl.id) {
                ctrl.parameterName = m.parameterName;
                ctrl.labelText = m.displayName;
                break;
            }
    if (updated.pluginName.isEmpty()) updated.pluginName = "MyPlugin";

    auto projectFolder   = outputFolder.getChildFile(updated.pluginName);
    auto sourceFolder    = projectFolder.getChildFile("Source");
    auto resourcesFolder = projectFolder.getChildFile("Resources");
    projectFolder.createDirectory();
    sourceFolder.createDirectory();
    resourcesFolder.createDirectory();

    bool ok = true;
    ok &= sourceFolder.getChildFile("PluginProcessor.h").replaceWithText(generatePluginProcessorH(updated, plan));
    ok &= sourceFolder.getChildFile("PluginProcessor.cpp").replaceWithText(generatePluginProcessorCpp(updated, plan));
    ok &= sourceFolder.getChildFile("PluginEditor.h").replaceWithText(generatePluginEditorH(updated));
    ok &= sourceFolder.getChildFile("PluginEditor.cpp").replaceWithText(generatePluginEditorCpp(updated));
    ok &= sourceFolder.getChildFile("CustomLookAndFeel.h").replaceWithText(generateCustomLookAndFeel(updated));
    ok &= projectFolder.getChildFile("CMakeLists.txt").replaceWithText(generateCMakeLists(updated));

    if (project.backgroundImagePath.isNotEmpty()) {
        juce::File bg(project.backgroundImagePath);
        if (bg.existsAsFile()) bg.copyFileTo(resourcesFolder.getChildFile("background.png"));
    }

    juce::String buildSh;
    buildSh << "#!/bin/bash\ncd \"$(dirname \"$0\")\"\n";
    buildSh << "git clone https://github.com/juce-framework/JUCE.git 2>/dev/null || true\n";
    buildSh << "mkdir -p build && cd build\ncmake .. -DCMAKE_BUILD_TYPE=Release\n";
    buildSh << "cmake --build . --config Release\necho 'Done!'\n";
    auto bs = projectFolder.getChildFile("build.sh");
    ok &= bs.replaceWithText(buildSh);
    bs.setExecutePermission(true);

    if (!ok) errorOut = "Failed to write some files.";
    return ok;
}
