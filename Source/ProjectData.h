#pragma once
#include <JuceHeader.h>

// Control types that can be placed on the canvas
enum class ControlType {
  Knob,
  HorizontalSlider,
  VerticalSlider,
  ToggleButton,
  TextButton,
  Label,
  PresetMenu
};

// Data for a single control on the canvas
struct ControlData {
  juce::String id;
  ControlType type = ControlType::Knob;
  juce::Rectangle<int> bounds;
  juce::String parameterName;
  juce::String labelText;
  juce::String targetDSPModule = "None";
  juce::String targetDSPParam = "None";
  juce::String knobImagePath;
  juce::Colour textColour = juce::Colours::white;
  juce::Colour backgroundColour = juce::Colours::transparentBlack;
  float fontSize = 12.0f;
  juce::String fontName = "Default";

  // Knob colors (for built-in styles) - OFF state
  juce::Colour knobOuterColour = juce::Colour(0xff3a3a4a);
  juce::Colour knobInnerColour = juce::Colour(0xff2a2a3a);
  juce::Colour knobIndicatorColour = juce::Colour(0xff7ac0a0);

  // Button ON state colors
  juce::Colour onOuterColour = juce::Colour(0xff4a5a4a);
  juce::Colour onInnerColour = juce::Colour(0xff3a4a3a);
  juce::Colour onIndicatorColour = juce::Colour(0xff90e0b0);

  // Preview state for design mode
  bool previewOn = false;
  float liveValue = 0.5f; // Used in Live mode for DSP preview

  // Style options
  int thumbStyle = 0;              // 0=circle, 1=square, 2=rectangle
  int buttonShape = 0;             // 0=circle, 1=square, 2=rectangle
  int trackStyle = 0;              // 0=rounded, 1=square
  float trackLength = 100.0f;      // 0-100% of component size (for sliders)
  bool presetExpanded = false;     // For preset menu - show expanded view
  bool presetShowFavorites = true; // Show favorites section
  bool presetShowRandom = true;    // Show random button

  // Explicit copy constructor - ensures all juce::String members are deep
  // copied
  ControlData() = default;
  ControlData(const ControlData &other)
      : id(juce::String(other.id)), type(other.type), bounds(other.bounds),
        parameterName(juce::String(other.parameterName)),
        labelText(juce::String(other.labelText)),
        targetDSPModule(juce::String(other.targetDSPModule)),
        targetDSPParam(juce::String(other.targetDSPParam)),
        knobImagePath(juce::String(other.knobImagePath)),
        textColour(other.textColour), backgroundColour(other.backgroundColour),
        fontSize(other.fontSize), fontName(juce::String(other.fontName)),
        knobOuterColour(other.knobOuterColour),
        knobInnerColour(other.knobInnerColour),
        knobIndicatorColour(other.knobIndicatorColour),
        onOuterColour(other.onOuterColour), onInnerColour(other.onInnerColour),
        onIndicatorColour(other.onIndicatorColour), previewOn(other.previewOn),
        liveValue(other.liveValue), thumbStyle(other.thumbStyle),
        buttonShape(other.buttonShape), trackStyle(other.trackStyle),
        trackLength(other.trackLength), presetExpanded(other.presetExpanded),
        presetShowFavorites(other.presetShowFavorites),
        presetShowRandom(other.presetShowRandom) {}

  ControlData &operator=(const ControlData &other) {
    if (this != &other) {
      id = juce::String(other.id);
      type = other.type;
      bounds = other.bounds;
      parameterName = juce::String(other.parameterName);
      labelText = juce::String(other.labelText);
      targetDSPModule = juce::String(other.targetDSPModule);
      targetDSPParam = juce::String(other.targetDSPParam);
      knobImagePath = juce::String(other.knobImagePath);
      textColour = other.textColour;
      backgroundColour = other.backgroundColour;
      fontSize = other.fontSize;
      fontName = juce::String(other.fontName);
      knobOuterColour = other.knobOuterColour;
      knobInnerColour = other.knobInnerColour;
      knobIndicatorColour = other.knobIndicatorColour;
      onOuterColour = other.onOuterColour;
      onInnerColour = other.onInnerColour;
      onIndicatorColour = other.onIndicatorColour;
      previewOn = other.previewOn;
      liveValue = other.liveValue;
      thumbStyle = other.thumbStyle;
      buttonShape = other.buttonShape;
      trackStyle = other.trackStyle;
      trackLength = other.trackLength;
      presetExpanded = other.presetExpanded;
      presetShowFavorites = other.presetShowFavorites;
      presetShowRandom = other.presetShowRandom;
    }
    return *this;
  }

  juce::var toVar() const {
    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
    obj->setProperty("id", id);
    obj->setProperty("type", static_cast<int>(type));
    obj->setProperty("x", bounds.getX());
    obj->setProperty("y", bounds.getY());
    obj->setProperty("width", bounds.getWidth());
    obj->setProperty("height", bounds.getHeight());
    obj->setProperty("parameterName", parameterName);
    obj->setProperty("labelText", labelText);
    obj->setProperty("targetDSPModule", targetDSPModule);
    obj->setProperty("targetDSPParam", targetDSPParam);
    obj->setProperty("knobImagePath", knobImagePath);
    obj->setProperty("textColour", textColour.toString());
    obj->setProperty("backgroundColour", backgroundColour.toString());
    obj->setProperty("fontSize", fontSize);
    obj->setProperty("fontName", fontName);
    obj->setProperty("knobOuterColour", knobOuterColour.toString());
    obj->setProperty("knobInnerColour", knobInnerColour.toString());
    obj->setProperty("knobIndicatorColour", knobIndicatorColour.toString());
    obj->setProperty("onOuterColour", onOuterColour.toString());
    obj->setProperty("onInnerColour", onInnerColour.toString());
    obj->setProperty("onIndicatorColour", onIndicatorColour.toString());
    obj->setProperty("thumbStyle", thumbStyle);
    obj->setProperty("buttonShape", buttonShape);
    obj->setProperty("trackStyle", trackStyle);
    obj->setProperty("trackLength", trackLength);
    return juce::var(obj.get());
  }

  static ControlData fromVar(const juce::var &v) {
    ControlData data;
    if (auto *obj = v.getDynamicObject()) {
      // Safe string conversion - avoid null String from missing properties
      auto safeString = [obj](const juce::Identifier &prop,
                              const juce::String &defaultVal = "") {
        return obj->hasProperty(prop) ? obj->getProperty(prop).toString()
                                      : defaultVal;
      };

      data.id = safeString("id");
      data.type =
          static_cast<ControlType>(static_cast<int>(obj->getProperty("type")));
      data.bounds = juce::Rectangle<int>(
          obj->getProperty("x"), obj->getProperty("y"),
          obj->getProperty("width"), obj->getProperty("height"));
      data.parameterName = safeString("parameterName");
      data.labelText = safeString("labelText");
      data.targetDSPModule = safeString("targetDSPModule", "None");
      data.targetDSPParam = safeString("targetDSPParam", "None");
      data.knobImagePath = safeString("knobImagePath");
      data.textColour = juce::Colour::fromString(safeString("textColour"));
      data.backgroundColour =
          juce::Colour::fromString(safeString("backgroundColour"));
      data.fontSize = obj->getProperty("fontSize");
      data.fontName = safeString("fontName", "Default");
      if (obj->hasProperty("knobOuterColour"))
        data.knobOuterColour = juce::Colour::fromString(
            obj->getProperty("knobOuterColour").toString());
      if (obj->hasProperty("knobInnerColour"))
        data.knobInnerColour = juce::Colour::fromString(
            obj->getProperty("knobInnerColour").toString());
      if (obj->hasProperty("knobIndicatorColour"))
        data.knobIndicatorColour = juce::Colour::fromString(
            obj->getProperty("knobIndicatorColour").toString());
      if (obj->hasProperty("onOuterColour"))
        data.onOuterColour = juce::Colour::fromString(
            obj->getProperty("onOuterColour").toString());
      if (obj->hasProperty("onInnerColour"))
        data.onInnerColour = juce::Colour::fromString(
            obj->getProperty("onInnerColour").toString());
      if (obj->hasProperty("onIndicatorColour"))
        data.onIndicatorColour = juce::Colour::fromString(
            obj->getProperty("onIndicatorColour").toString());
      if (obj->hasProperty("thumbStyle"))
        data.thumbStyle = (int)obj->getProperty("thumbStyle");
      if (obj->hasProperty("buttonShape"))
        data.buttonShape = (int)obj->getProperty("buttonShape");
      if (obj->hasProperty("trackStyle"))
        data.trackStyle = (int)obj->getProperty("trackStyle");
      if (obj->hasProperty("trackLength"))
        data.trackLength = (float)obj->getProperty("trackLength");
    }
    return data;
  }
};

// Project data containing all design information
class ProjectData {
public:
  ProjectData() = default;

  // Canvas settings
  int canvasWidth = 800;
  int canvasHeight = 600;
  juce::String backgroundImagePath;
  juce::Colour canvasBackgroundColour = juce::Colour(0xff1a1a2e);

  // Plugin metadata
  juce::String pluginName = "MyPlugin";
  juce::String companyName = "PLUGIN CORP.";

  // Custom DSP files loaded from AI (ChatGPT / Claude / etc.)
  // If set, these replace the auto-generated stubs on export
  juce::String customProcessorHPath;
  juce::String customProcessorCppPath;

  // Build system paths
  juce::String jucePath = "/Users/jade/JUCE"; // absolute path to JUCE folder
  juce::String lastExportPath;                // folder of last exported project

  // Controls on the canvas
  std::vector<ControlData> controls;

  // Knob image library
  juce::StringArray knobImagePaths;

  // Available fonts
  juce::StringArray customFontPaths;

  // Generate unique ID for new control
  juce::String generateControlId() {
    return "control_" + juce::String(nextControlId++);
  }

  // Save project to JSON file
  bool saveToFile(const juce::File &file) const {
    juce::DynamicObject::Ptr root = new juce::DynamicObject();

    root->setProperty("canvasWidth", canvasWidth);
    root->setProperty("canvasHeight", canvasHeight);
    root->setProperty("backgroundImagePath", backgroundImagePath);
    root->setProperty("canvasBackgroundColour",
                      canvasBackgroundColour.toString());
    root->setProperty("pluginName", pluginName);
    root->setProperty("companyName", companyName);
    root->setProperty("customProcessorHPath", customProcessorHPath);
    root->setProperty("customProcessorCppPath", customProcessorCppPath);

    juce::Array<juce::var> controlsArray;
    for (const auto &ctrl : controls)
      controlsArray.add(ctrl.toVar());
    root->setProperty("controls", controlsArray);

    juce::Array<juce::var> knobsArray;
    for (const auto &path : knobImagePaths)
      knobsArray.add(path);
    root->setProperty("knobImagePaths", knobsArray);

    juce::var json(root.get());
    return file.replaceWithText(juce::JSON::toString(json));
  }

  // Load project from JSON file
  bool loadFromFile(const juce::File &file) {
    if (!file.existsAsFile())
      return false;

    auto json = juce::JSON::parse(file);
    if (!json.isObject())
      return false;

    auto *obj = json.getDynamicObject();
    canvasWidth = obj->getProperty("canvasWidth");
    canvasHeight = obj->getProperty("canvasHeight");
    backgroundImagePath = obj->getProperty("backgroundImagePath").toString();
    canvasBackgroundColour = juce::Colour::fromString(
        obj->getProperty("canvasBackgroundColour").toString());
    pluginName = obj->getProperty("pluginName").toString();
    companyName = obj->getProperty("companyName").toString();
    if (obj->hasProperty("customProcessorHPath"))
      customProcessorHPath =
          obj->getProperty("customProcessorHPath").toString();
    if (obj->hasProperty("customProcessorCppPath"))
      customProcessorCppPath =
          obj->getProperty("customProcessorCppPath").toString();

    controls.clear();
    if (auto *arr = obj->getProperty("controls").getArray()) {
      for (const auto &v : *arr)
        controls.push_back(ControlData::fromVar(v));
    }

    knobImagePaths.clear();
    if (auto *arr = obj->getProperty("knobImagePaths").getArray()) {
      for (const auto &v : *arr)
        knobImagePaths.add(v.toString());
    }

    return true;
  }

private:
  int nextControlId = 1;
};
