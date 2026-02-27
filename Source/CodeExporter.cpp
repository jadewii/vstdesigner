#include "CodeExporter.h"
#include <regex>

juce::String CodeExporter::getSliderStyleName(ControlType type) {
  switch (type) {
  case ControlType::Knob:
    return "RotaryHorizontalVerticalDrag";
  case ControlType::HorizontalSlider:
    return "LinearHorizontal";
  case ControlType::VerticalSlider:
    return "LinearVertical";
  default:
    return "";
  }
}

juce::String CodeExporter::generatePluginEditorH(const ProjectData &project) {
  juce::String code;

  code << "#pragma once\n";
  code << "#include <juce_gui_basics/juce_gui_basics.h>\n";
  code << "#include \"PluginProcessor.h\"\n";
  code << "#include \"PresetManager.h\"\n\n";

  // Custom LookAndFeel — filled circle knobs matching VST Designer canvas
  // preview
  code << "class PluginLookAndFeel : public juce::LookAndFeel_V4 {\n";
  code << "public:\n";

  // Rotary Slider
  code << "  void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int "
          "h,\n";
  code << "      float sliderPos, float startAngle, float endAngle,\n";
  code << "      juce::Slider& s) override {\n";
  code << "    auto bounds = juce::Rectangle<int>(x, y, w, "
          "h).toFloat().reduced(10.0f);\n";
  code << "    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) "
          "* 0.4f;\n";
  code << "    if (radius < 5.0f) return;\n";
  code << "    auto cx = bounds.getCentreX(), cy = bounds.getCentreY();\n";
  code << "    float angle = startAngle + sliderPos * (endAngle - "
          "startAngle);\n";
  code << "    auto outerColor = "
          "s.findColour(juce::Slider::rotarySliderOutlineColourId);\n";
  code << "    auto innerColor = "
          "s.findColour(juce::Slider::rotarySliderFillColourId);\n";
  code << "    auto indColor = s.findColour(juce::Slider::thumbColourId);\n\n";

  code << "    // Outer ring\n";
  code << "    g.setColour(outerColor);\n";
  code << "    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * "
          "2.0f);\n";
  code << "    // Inner circle\n";
  code << "    float innerRadius = radius * 0.8f;\n";
  code << "    g.setColour(innerColor);\n";
  code << "    g.fillEllipse(cx - innerRadius, cy - innerRadius, innerRadius * "
          "2.0f, innerRadius * 2.0f);\n";
  code << "    // Indicator line\n";
  code << "    juce::Path p;\n";
  code << "    float indLen = radius * 0.6f;\n";
  code << "    p.addRectangle(-1.5f, -radius, 3.0f, indLen);\n";
  code << "    "
          "p.applyTransform(juce::AffineTransform::rotation(angle).translated("
          "cx, cy));\n";
  code << "    g.setColour(indColor);\n";
  code << "    g.fillPath(p);\n";
  code << "  }\n\n";

  // Linear Slider
  code << "  void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int "
          "h,\n";
  code << "      float sliderPos, float minSliderPos, float maxSliderPos,\n";
  code << "      const juce::Slider::SliderStyle style, juce::Slider& s) "
          "override {\n";
  code << "    auto tkW = 6.0f;\n";
  code << "    auto thumbSz = 18.0f;\n";
  code << "    auto outerColor = "
          "s.findColour(juce::Slider::rotarySliderOutlineColourId);\n";
  code << "    auto indColor = s.findColour(juce::Slider::thumbColourId);\n\n";

  code << "    if (style == juce::Slider::LinearVertical) {\n";
  code << "      float tkX = x + (w - tkW) * 0.5f;\n";
  code << "      // Track background\n";
  code << "      g.setColour(outerColor.darker(0.6f));\n";
  code << "      g.fillRect(tkX, (float)y, tkW, (float)h);\n";
  code << "      // Filled track from bottom up\n";
  code << "      float fillH = h * (1.0f - (sliderPos - y) / (float)h);\n";
  code << "      float fillY = y + (h - fillH);\n";
  code << "      g.setColour(outerColor);\n";
  code << "      g.fillRect(tkX, fillY, tkW, fillH);\n";
  code << "      // Thumb (square 18px)\n";
  code << "      float tX = x + (w - thumbSz) * 0.5f;\n";
  code << "      float tY = sliderPos - thumbSz * 0.5f;\n";
  code << "      g.setColour(indColor);\n";
  code << "      g.fillRect(tX, tY, thumbSz, thumbSz);\n";
  code << "    }\n";
  code << "  }\n\n";

  // Toggle Button
  code << "  void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b,\n";
  code << "      bool, bool) override {\n";
  code << "    auto bounds = b.getLocalBounds().toFloat();\n";
  code << "    bool isOn = b.getToggleState();\n";
  code << "    auto onOuter = "
          "b.findColour(juce::TextButton::buttonOnColourId);\n";
  code
      << "    auto onInner = b.findColour(juce::TextButton::buttonColourId);\n";
  code << "    auto offOuter = "
          "b.findColour(juce::TextButton::buttonColourId).darker(0.4f);\n";
  code << "    auto offInner = "
          "b.findColour(juce::TextButton::buttonColourId).darker(0.2f);\n";
  code << "    auto textColor = "
          "b.findColour(juce::TextButton::textColourOffId);\n\n";

  code << "    float rad = 6.0f;\n";
  code << "    float bor = 4.0f;\n";
  code << "    if (isOn) {\n";
  code << "      g.setColour(onOuter); g.fillRoundedRectangle(bounds, rad);\n";
  code << "      g.setColour(onInner); "
          "g.fillRoundedRectangle(bounds.reduced(bor), rad - 2.0f);\n";
  code << "    } else {\n";
  code << "      g.setColour(offOuter); g.fillRoundedRectangle(bounds, rad);\n";
  code << "      g.setColour(offInner); "
          "g.fillRoundedRectangle(bounds.reduced(bor), rad - 2.0f);\n";
  code << "    }\n";
  code << "    g.setColour(textColor);\n";
  code << "    g.setFont(juce::FontOptions(12.0f));\n";
  code << "    g.drawText(b.getButtonText(), bounds.toNearestInt(), "
          "juce::Justification::centred, true);\n";
  code << "  }\n\n";

  // ComboBox
  code << "  void drawComboBox(juce::Graphics& g, int w, int h, bool,\n";
  code << "      int, int, int, int, juce::ComboBox& b) override {\n";
  code << "    auto bounds = juce::Rectangle<int>(0, 0, w, h).toFloat();\n";
  code
      << "    g.setColour(b.findColour(juce::ComboBox::backgroundColourId));\n";
  code << "    g.fillRoundedRectangle(bounds, 8.0f);\n";
  code << "    float lx = bounds.getRight() - 30.0f;\n";
  code << "    g.setColour(juce::Colours::white.withAlpha(0.5f));\n";
  code << "    g.drawLine(lx, bounds.getY() + 8.0f, lx, bounds.getBottom() - "
          "8.0f, 1.0f);\n";
  code << "  }\n";

  code << "};\n\n";

  code << "class " << project.pluginName
       << "AudioProcessorEditor : public juce::AudioProcessorEditor {\n";
  code << "public:\n";
  code << "  explicit " << project.pluginName << "AudioProcessorEditor("
       << project.pluginName << "AudioProcessor&);\n";
  code << "  ~" << project.pluginName << "AudioProcessorEditor() override;\n";
  code << "  void paint(juce::Graphics&) override;\n";
  code << "  void resized() override;\n\n";
  code << "private:\n";
  code << "  " << project.pluginName << "AudioProcessor& processorRef;\n";
  code << "  PluginLookAndFeel lnf;\n";
  code << "  std::unique_ptr<PresetManager> presetManager;\n\n";

  // Track declared members to prevent duplicates
  juce::StringArray declaredMembers;

  // Declare controls
  for (const auto &ctrl : project.controls) {
    if (declaredMembers.contains(ctrl.id))
      continue;

    juce::String typeName = getControlTypeName(ctrl.type);
    code << "  juce::" << typeName << " " << ctrl.id << ";\n";
    declaredMembers.add(ctrl.id);

    if (ctrl.type == ControlType::Knob ||
        ctrl.type == ControlType::HorizontalSlider ||
        ctrl.type == ControlType::VerticalSlider) {
      juce::String labelId = ctrl.id + "Label";
      if (!declaredMembers.contains(labelId)) {
        code << "  juce::Label " << labelId << ";\n";
        declaredMembers.add(labelId);
      }
    }
    // PresetMenu needs prev/next buttons and a name label
    if (ctrl.type == ControlType::PresetMenu) {
      juce::String prevId = ctrl.id + "Prev";
      juce::String nextId = ctrl.id + "Next";
      juce::String nameId = ctrl.id + "Name";
      if (!declaredMembers.contains(prevId)) {
        code << "  juce::TextButton " << prevId << ";\n";
        code << "  juce::TextButton " << nextId << ";\n";
        code << "  juce::Label " << nameId << ";\n";
        declaredMembers.add(prevId);
        declaredMembers.add(nextId);
        declaredMembers.add(nameId);
      }
    }
  }

  code << "\n  // Parameter attachments\n";
  code << "  using SliderAttachment = "
          "juce::AudioProcessorValueTreeState::SliderAttachment;\n";
  code << "  using ButtonAttachment = "
          "juce::AudioProcessorValueTreeState::ButtonAttachment;\n";

  declaredMembers.clear();
  for (const auto &ctrl : project.controls) {
    juce::String attId = ctrl.id + "Att";
    if (declaredMembers.contains(attId))
      continue;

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

  code << "\n  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR("
       << project.pluginName << "AudioProcessorEditor)\n";
  code << "};\n";

  return code;
}

juce::String CodeExporter::generatePluginEditorCpp(const ProjectData &project) {
  juce::String code;

  code << "#include \"PluginEditor.h\"\n";
  code << "#include \"BinaryData.h\"\n\n";

  // Constructor
  code << project.pluginName << "AudioProcessorEditor::" << project.pluginName
       << "AudioProcessorEditor(" << project.pluginName
       << "AudioProcessor& p)\n";
  code << "    : AudioProcessorEditor(&p), processorRef(p) {\n";
  code << "  setSize(" << project.canvasWidth << ", " << project.canvasHeight
       << ");\n";
  code << "  setLookAndFeel(&lnf);\n\n";
  code << "  // Initialize preset manager\n";
  code << "  presetManager = std::make_unique<PresetManager>(\""
       << project.pluginName << "\");\n";
  code << "  presetManager->onPresetLoaded = [this](const "
          "std::map<juce::String, float>& params) {\n";
  code << "    for (const auto& pair : params) {\n";
  code << "      if (auto* param = "
          "processorRef.getApvts().getParameter(pair.first))\n";
  code << "        "
          "param->setValueNotifyingHost(param->convertTo0to1(pair.second));\n";
  code << "    }\n";
  code << "  };\n\n";

  // Track initialized controls to prevent duplicates
  juce::StringArray initializedControls;

  // Setup each control
  for (const auto &ctrl : project.controls) {
    if (initializedControls.contains(ctrl.id))
      continue;

    if (ctrl.type == ControlType::Knob ||
        ctrl.type == ControlType::HorizontalSlider ||
        ctrl.type == ControlType::VerticalSlider) {
      code << "  // " << ctrl.labelText << "\n";
      code << "  " << ctrl.id
           << ".setSliderStyle(juce::Slider::" << getSliderStyleName(ctrl.type)
           << ");\n";
      code << "  " << ctrl.id
           << ".setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);\n";
      if (ctrl.type == ControlType::Knob) {
        code
            << "  " << ctrl.id
            << ".setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,\n";
        code << "                          juce::MathConstants<float>::pi * "
                "2.75f, true);\n";
      }
      // Custom colors from vstdesign
      code << "  " << ctrl.id
           << ".setColour(juce::Slider::rotarySliderOutlineColourId, "
              "juce::Colour("
           << colourToHex(ctrl.knobOuterColour) << "));\n";
      code << "  " << ctrl.id
           << ".setColour(juce::Slider::thumbColourId, juce::Colour("
           << colourToHex(ctrl.knobInnerColour) << "));\n";
      code << "  " << ctrl.id
           << ".setColour(juce::Slider::rotarySliderFillColourId, juce::Colour("
           << colourToHex(ctrl.knobIndicatorColour) << "));\n";
      code << "  " << ctrl.id
           << ".setColour(juce::Slider::trackColourId, juce::Colour("
           << colourToHex(ctrl.knobOuterColour) << "));\n";
      code << "  addAndMakeVisible(" << ctrl.id << ");\n";
      code << "  " << ctrl.id << "Label.setText(\"" << ctrl.labelText
           << "\", juce::dontSendNotification);\n";
      code << "  " << ctrl.id << "Label.setFont(juce::FontOptions("
           << ctrl.fontSize << ".0f).withStyle(\"Bold\"));\n";
      code << "  " << ctrl.id
           << "Label.setColour(juce::Label::textColourId, juce::Colour("
           << colourToHex(ctrl.textColour) << "));\n";
      code << "  " << ctrl.id
           << "Label.setJustificationType(juce::Justification::centred);\n";
      code << "  addAndMakeVisible(" << ctrl.id << "Label);\n";
      code << "  " << ctrl.id
           << "Att = "
              "std::make_unique<SliderAttachment>(processorRef.getApvts(), \""
           << ctrl.parameterName << "\", " << ctrl.id << ");\n\n";
      initializedControls.add(ctrl.id);
    } else if (ctrl.type == ControlType::ToggleButton) {
      code << "  // " << ctrl.labelText << "\n";
      code << "  " << ctrl.id << ".setButtonText(\"" << ctrl.labelText
           << "\");\n";
      // Custom toggle colors
      code << "  " << ctrl.id
           << ".setColour(juce::ToggleButton::tickColourId, juce::Colour("
           << colourToHex(ctrl.onIndicatorColour) << "));\n";
      code << "  " << ctrl.id
           << ".setColour(juce::ToggleButton::tickDisabledColourId, "
              "juce::Colour("
           << colourToHex(ctrl.knobIndicatorColour) << "));\n";
      code << "  addAndMakeVisible(" << ctrl.id << ");\n";
      code << "  " << ctrl.id
           << "Att = "
              "std::make_unique<ButtonAttachment>(processorRef.getApvts(), \""
           << ctrl.parameterName << "\", " << ctrl.id << ");\n\n";
      initializedControls.add(ctrl.id);
    } else if (ctrl.type == ControlType::TextButton) {
      code << "  // " << ctrl.labelText << "\n";
      code << "  " << ctrl.id << ".setButtonText(\"" << ctrl.labelText
           << "\");\n";
      code << "  " << ctrl.id
           << ".setColour(juce::TextButton::buttonColourId, juce::Colour("
           << colourToHex(ctrl.knobOuterColour) << "));\n";
      code << "  " << ctrl.id
           << ".setColour(juce::TextButton::buttonOnColourId, juce::Colour("
           << colourToHex(ctrl.onOuterColour) << "));\n";
      code << "  " << ctrl.id
           << ".setColour(juce::TextButton::textColourOffId, juce::Colour("
           << colourToHex(ctrl.textColour) << "));\n";
      // Wire up SAVE / LOAD buttons to the preset manager
      juce::String label = ctrl.labelText.trim().toUpperCase();
      if (label == "SAVE") {
        code << "  " << ctrl.id << ".onClick = [this] {\n";
        code << "    auto dialog = std::make_shared<juce::AlertWindow>(\"Save "
                "Preset\",\n";
        code << "        \"Enter a name for this preset:\", "
                "juce::MessageBoxIconType::NoIcon);\n";
        code << "    dialog->addTextEditor(\"name\", "
                "presetManager->getCurrentPresetName());\n";
        code << "    dialog->addButton(\"Save\", 1);\n";
        code << "    dialog->addButton(\"Cancel\", 0);\n";
        code << "    dialog->enterModalState(true, "
                "juce::ModalCallbackFunction::create(\n";
        code << "      [this, dialog](int result) {\n";
        code << "        if (result == 1) {\n";
        code << "          juce::String presetName = "
                "dialog->getTextEditorContents(\"name\").trim();\n";
        code << "          if (presetName.isEmpty()) presetName = \"My "
                "Preset\";\n";
        code << "          auto& apvts = processorRef.getApvts();\n";
        code << "          std::map<juce::String, float> params;\n";
        code << "          for (auto* p : apvts.processor.getParameters())\n";
        code << "            if (auto* rp = "
                "dynamic_cast<juce::RangedAudioParameter*>(p))\n";
        code << "              params[rp->paramID] = "
                "rp->convertFrom0to1(rp->getValue());\n";
        code << "          presetManager->savePreset(presetName, params);\n";
        code << "        }\n";
        code << "      }), true);\n";
        code << "  };\n";
      } else if (label == "LOAD") {
        code << "  " << ctrl.id << ".onClick = [this] {\n";
        code << "    int numPresets = presetManager->getNumPresets();\n";
        code << "    if (numPresets == 0) {\n";
        code << "      "
                "juce::AlertWindow::showMessageBoxAsync(juce::"
                "MessageBoxIconType::InfoIcon,\n";
        code << "          \"No Presets\", \"No saved presets found.\");\n";
        code << "      return;\n";
        code << "    }\n";
        code << "    juce::PopupMenu menu;\n";
        code << "    for (int i = 0; i < numPresets; ++i)\n";
        code << "      menu.addItem(i + 1, "
                "presetManager->getPreset(i).name);\n";
        code << "    "
                "menu.showMenuAsync(juce::PopupMenu::Options()."
                "withTargetComponent(&"
             << ctrl.id << "),\n";
        code << "      [this](int result) {\n";
        code << "        if (result > 0) presetManager->loadPreset(result - "
                "1);\n";
        code << "      });\n";
        code << "  };\n";
      }
      code << "  addAndMakeVisible(" << ctrl.id << ");\n\n";
      initializedControls.add(ctrl.id);
    } else if (ctrl.type == ControlType::Label) {
      code << "  // " << ctrl.labelText << "\n";
      code << "  " << ctrl.id << ".setText(\"" << ctrl.labelText
           << "\", juce::dontSendNotification);\n";
      code << "  " << ctrl.id << ".setFont(juce::FontOptions(" << ctrl.fontSize
           << ".0f).withStyle(\"Bold\"));\n";
      code << "  " << ctrl.id
           << ".setColour(juce::Label::textColourId, juce::Colour("
           << colourToHex(ctrl.textColour) << "));\n";
      code << "  " << ctrl.id
           << ".setJustificationType(juce::Justification::centred);\n";
      code << "  addAndMakeVisible(" << ctrl.id << ");\n\n";
      initializedControls.add(ctrl.id);
    } else if (ctrl.type == ControlType::PresetMenu) {
      // Preset navigation bar: [<] [Preset Name] [>]
      juce::String prevId = ctrl.id + "Prev";
      juce::String nextId = ctrl.id + "Next";
      juce::String nameId = ctrl.id + "Name";
      code << "  // Preset menu bar\n";
      // Style the nav buttons using the control's colors
      code << "  " << prevId << ".setButtonText(\"<\");\n";
      code << "  " << prevId
           << ".setColour(juce::TextButton::buttonColourId, juce::Colour("
           << colourToHex(ctrl.knobOuterColour) << "));\n";
      code << "  " << prevId
           << ".setColour(juce::TextButton::buttonOnColourId, juce::Colour("
           << colourToHex(ctrl.knobInnerColour) << "));\n";
      code << "  " << prevId
           << ".setColour(juce::TextButton::textColourOffId, juce::Colour("
           << colourToHex(ctrl.textColour) << "));\n";
      code << "  " << prevId << ".onClick = [this] {\n";
      code << "    presetManager->previousPreset();\n";
      code << "    " << nameId
           << ".setText(presetManager->getCurrentPresetName(), "
              "juce::dontSendNotification);\n";
      code << "    if (presetManager->onPresetLoaded) {\n";
      code << "      auto p = "
              "presetManager->getPreset(presetManager->getCurrentPresetIndex())"
              ";\n";
      code << "      presetManager->onPresetLoaded(p.parameterValues);\n";
      code << "    }\n";
      code << "  };\n";
      code << "  addAndMakeVisible(" << prevId << ");\n\n";

      code << "  " << nextId << ".setButtonText(\">\");\n";
      code << "  " << nextId
           << ".setColour(juce::TextButton::buttonColourId, juce::Colour("
           << colourToHex(ctrl.knobOuterColour) << "));\n";
      code << "  " << nextId
           << ".setColour(juce::TextButton::buttonOnColourId, juce::Colour("
           << colourToHex(ctrl.knobInnerColour) << "));\n";
      code << "  " << nextId
           << ".setColour(juce::TextButton::textColourOffId, juce::Colour("
           << colourToHex(ctrl.textColour) << "));\n";
      code << "  " << nextId << ".onClick = [this] {\n";
      code << "    presetManager->nextPreset();\n";
      code << "    " << nameId
           << ".setText(presetManager->getCurrentPresetName(), "
              "juce::dontSendNotification);\n";
      code << "    if (presetManager->onPresetLoaded) {\n";
      code << "      auto p = "
              "presetManager->getPreset(presetManager->getCurrentPresetIndex())"
              ";\n";
      code << "      presetManager->onPresetLoaded(p.parameterValues);\n";
      code << "    }\n";
      code << "  };\n";
      code << "  addAndMakeVisible(" << nextId << ");\n\n";

      // Preset name label
      code << "  " << nameId
           << ".setText(presetManager->getCurrentPresetName(), "
              "juce::dontSendNotification);\n";
      code << "  " << nameId << ".setFont(juce::FontOptions().withHeight("
           << ctrl.fontSize << ".0f).withStyle(\"Bold\"));\n";
      code << "  " << nameId
           << ".setColour(juce::Label::textColourId, juce::Colour("
           << colourToHex(ctrl.textColour) << "));\n";
      code << "  " << nameId
           << ".setColour(juce::Label::backgroundColourId, juce::Colour("
           << colourToHex(ctrl.knobOuterColour) << "));\n";
      code << "  " << nameId
           << ".setJustificationType(juce::Justification::centred);\n";
      code << "  addAndMakeVisible(" << nameId << ");\n\n";
      // Hide the ComboBox — we replaced it with the custom nav bar
      code << "  " << ctrl.id << ".setVisible(false);\n\n";
      initializedControls.add(ctrl.id);
    }
  }

  code << "}\n\n";

  // Destructor
  code << project.pluginName << "AudioProcessorEditor::~" << project.pluginName
       << "AudioProcessorEditor() { setLookAndFeel(nullptr); }\n\n";

  // Paint
  code << "void " << project.pluginName
       << "AudioProcessorEditor::paint(juce::Graphics& g) {\n";
  code << "  g.fillAll(juce::Colour(0xff1a1a2e));\n";
  code << "#if JUCE_TARGET_HAS_BINARY_DATA\n";
  code << "  if (BinaryData::background_pngSize > 0) {\n";
  code << "    juce::Image bg = juce::ImageCache::getFromMemory(\n";
  code << "        BinaryData::background_png, "
          "(int)BinaryData::background_pngSize);\n";
  code << "    if (bg.isValid())\n";
  code << "      g.drawImage(bg, getLocalBounds().toFloat(),\n";
  code << "                  juce::RectanglePlacement::stretchToFit);\n";
  code << "  }\n";
  code << "#endif\n";
  code << "}\n\n";

  // Resized
  code << "void " << project.pluginName
       << "AudioProcessorEditor::resized() {\n";

  juce::StringArray positionedControls;
  for (const auto &ctrl : project.controls) {
    // Skip if already positioned
    if (positionedControls.contains(ctrl.id))
      continue;

    if (ctrl.type == ControlType::PresetMenu) {
      // Split the control's bounds into [<] [Name Label] [>]
      int btnW = ctrl.bounds.getHeight(); // square arrow buttons
      int x = ctrl.bounds.getX();
      int y = ctrl.bounds.getY();
      int w = ctrl.bounds.getWidth();
      int h = ctrl.bounds.getHeight();
      int nameW = w - btnW * 2;
      juce::String prevId = ctrl.id + "Prev";
      juce::String nextId = ctrl.id + "Next";
      juce::String nameId = ctrl.id + "Name";
      code << "  " << prevId << ".setBounds(" << x << ", " << y << ", " << btnW
           << ", " << h << ");\n";
      code << "  " << nameId << ".setBounds(" << (x + btnW) << ", " << y << ", "
           << nameW << ", " << h << ");\n";
      code << "  " << nextId << ".setBounds(" << (x + btnW + nameW) << ", " << y
           << ", " << btnW << ", " << h << ");\n";
      positionedControls.add(ctrl.id);
      continue;
    }

    code << "  " << ctrl.id << ".setBounds(" << ctrl.bounds.getX() << ", "
         << ctrl.bounds.getY() << ", " << ctrl.bounds.getWidth() << ", "
         << ctrl.bounds.getHeight() << ");\n";

    // Label positioning for knobs/sliders
    if (ctrl.type == ControlType::Knob) {
      code << "  " << ctrl.id << "Label.setBounds(" << ctrl.bounds.getX()
           << ", " << (ctrl.bounds.getBottom() - 20) << ", "
           << ctrl.bounds.getWidth() << ", 20);\n";
    } else if (ctrl.type == ControlType::HorizontalSlider ||
               ctrl.type == ControlType::VerticalSlider) {
      code << "  " << ctrl.id << "Label.setBounds(" << ctrl.bounds.getX()
           << ", " << (ctrl.bounds.getY() - 18) << ", "
           << ctrl.bounds.getWidth() << ", 18);\n";
    }
    positionedControls.add(ctrl.id);
  }

  code << "}\n";

  return code;
}

bool CodeExporter::exportToFolder(const ProjectData &project,
                                  const juce::File &folder) {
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

juce::String CodeExporter::generatePluginProcessorH(const ProjectData &project,
                                                    const AIDSPPlan &plan) {
  // If the AI generated custom headers, use them instead of the stub
  if (!plan.customHeaderCode.isEmpty()) {
    return plan.customHeaderCode;
  }

  juce::String code;
  juce::String name =
      project.pluginName.isEmpty() ? "MyPlugin" : project.pluginName;

  code << "#pragma once\n";
  code << "#include <juce_audio_processors/juce_audio_processors.h>\n";
  code << "#include <juce_dsp/juce_dsp.h>\n\n";
  code << "class " << name
       << "AudioProcessor : public juce::AudioProcessor {\n";
  code << "public:\n";
  code << "    " << name << "AudioProcessor();\n";
  code << "    ~" << name << "AudioProcessor() override;\n\n";
  code << "    void prepareToPlay(double sampleRate, int samplesPerBlock) "
          "override;\n";
  code << "    void releaseResources() override;\n";
  code << "    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) "
          "override;\n\n";
  code << "    juce::AudioProcessorEditor* createEditor() override;\n";
  code << "    bool hasEditor() const override { return true; }\n\n";
  code << "    const juce::String getName() const override { return "
          "JucePlugin_Name; }\n";
  code << "    bool acceptsMidi() const override { return false; }\n";
  code << "    bool producesMidi() const override { return false; }\n";
  code
      << "    double getTailLengthSeconds() const override { return 0.0; }\n\n";
  code << "    int getNumPrograms() override { return 1; }\n";
  code << "    int getCurrentProgram() override { return 0; }\n";
  code << "    void setCurrentProgram(int) override {}\n";
  code
      << "    const juce::String getProgramName(int) override { return {}; }\n";
  code
      << "    void changeProgramName(int, const juce::String&) override {}\n\n";
  code << "    void getStateInformation(juce::MemoryBlock& destData) "
          "override;\n";
  code << "    void setStateInformation(const void* data, int sizeInBytes) "
          "override;\n\n";
  code << "    juce::AudioProcessorValueTreeState& getApvts() { return apvts; "
          "}\n\n";
  code << "private:\n";
  code << "    juce::AudioProcessorValueTreeState apvts;\n";
  code << "    juce::AudioProcessorValueTreeState::ParameterLayout "
          "createParameterLayout();\n\n";

  // Scan controls to see which DSP modules are needed
  bool hasReverb = false;
  bool hasDelay = false;
  bool hasFilter = false;
  bool hasChorus = false;
  bool hasTape = false;

  for (const auto &ctrl : project.controls) {
    juce::String mod = ctrl.targetDSPModule.trim().toLowerCase();
    if (mod == "reverb")
      hasReverb = true;
    else if (mod == "delay")
      hasDelay = true;
    else if (mod == "filter")
      hasFilter = true;
    else if (mod == "chorus")
      hasChorus = true;
    else if (mod == "tape")
      hasTape = true;
  }

  code << "    // --- DSP Modules ---\n";
  if (hasReverb) {
    code << "    juce::dsp::Reverb reverb;\n";
    code << "    juce::dsp::Reverb::Parameters reverbParams;\n";
  }
  if (hasDelay) {
    code << "    juce::dsp::DelayLine<float> delayLine { 44100 };\n";
    code << "    float delayMix = 0.5f;\n";
    code << "    std::vector<float> delayFeedbackBufferL, "
            "delayFeedbackBufferR;\n";
    code << "    int delayWritePosition = 0;\n";
  }
  if (hasFilter) {
    code << "    juce::dsp::StateVariableTPTFilter<float> filter;\n";
  }
  if (hasChorus) {
    code << "    juce::dsp::Chorus<float> chorus;\n";
  }
  if (hasTape) {
    code << "    juce::dsp::WaveShaper<float> tapeSaturation { [](float x) { "
            "return std::tanh(x); } };\n";
    code << "    juce::dsp::StateVariableTPTFilter<float> tapeLowpass;\n";
  }

  code << "\n    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(" << name
       << "AudioProcessor)\n";
  code << "};\n";

  return code;
}

juce::String
CodeExporter::generatePluginProcessorCpp(const ProjectData &project,
                                         const AIDSPPlan &plan) {
  // If the AI generated custom C++ code, use it instead of the stub
  if (!plan.customCppCode.isEmpty()) {
    return plan.customCppCode;
  }

  juce::String code;
  juce::String name =
      project.pluginName.isEmpty() ? "MyPlugin" : project.pluginName;

  code << "#include \"PluginProcessor.h\"\n";
  code << "#include \"PluginEditor.h\"\n\n";

  // Constructor
  code << name << "AudioProcessor::" << name << "AudioProcessor()\n";
  code << "    : AudioProcessor(BusesProperties()\n";
  code << "        .withInput(\"Input\", juce::AudioChannelSet::stereo(), "
          "true)\n";
  code << "        .withOutput(\"Output\", juce::AudioChannelSet::stereo(), "
          "true)),\n";
  code << "      apvts(*this, nullptr, \"Parameters\", "
          "createParameterLayout()) {\n";
  code << "}\n\n";

  code << name << "AudioProcessor::~" << name << "AudioProcessor() {}\n\n";

  // Parameter layout
  code << "juce::AudioProcessorValueTreeState::ParameterLayout " << name
       << "AudioProcessor::createParameterLayout() {\n";
  code << "    std::vector<std::unique_ptr<juce::RangedAudioParameter>> "
          "params;\n\n";

  for (const auto &ctrl : project.controls) {
    if (ctrl.type == ControlType::Knob ||
        ctrl.type == ControlType::HorizontalSlider ||
        ctrl.type == ControlType::VerticalSlider) {
      code << "    "
              "params.push_back(std::make_unique<juce::AudioParameterFloat>(\n";
      code << "        \"" << ctrl.parameterName << "\", \"" << ctrl.labelText
           << "\",\n";
      code << "        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), "
              "0.5f));\n\n";
    } else if (ctrl.type == ControlType::ToggleButton) {
      code << "    "
              "params.push_back(std::make_unique<juce::AudioParameterBool>(\n";
      code << "        \"" << ctrl.parameterName << "\", \"" << ctrl.labelText
           << "\", false));\n\n";
    }
  }

  code << "    return { params.begin(), params.end() };\n";
  code << "}\n\n";

  // Prepare to play
  code << "void " << name
       << "AudioProcessor::prepareToPlay(double sampleRate, int "
          "samplesPerBlock) {\n";
  code << "    juce::dsp::ProcessSpec spec;\n";
  code << "    spec.sampleRate = sampleRate;\n";
  code << "    spec.maximumBlockSize = samplesPerBlock;\n";
  code << "    spec.numChannels = getTotalNumOutputChannels();\n\n";

  bool hasReverb = false, hasDelay = false, hasFilter = false,
       hasChorus = false, hasTape = false;
  for (const auto &ctrl : project.controls) {
    juce::String mod = ctrl.targetDSPModule.trim().toLowerCase();
    if (mod == "reverb")
      hasReverb = true;
    else if (mod == "delay")
      hasDelay = true;
    else if (mod == "filter")
      hasFilter = true;
    else if (mod == "chorus")
      hasChorus = true;
    else if (mod == "tape")
      hasTape = true;
  }

  if (hasReverb) {
    code << "    reverb.prepare(spec);\n";
  }
  if (hasDelay) {
    code << "    delayLine.prepare(spec);\n";
    code << "    delayLine.setMaximumDelayInSamples(sampleRate * 2.0);\n";
    code << "    delayFeedbackBufferL.resize(spec.maximumBlockSize, 0.0f);\n";
    code << "    delayFeedbackBufferR.resize(spec.maximumBlockSize, 0.0f);\n";
  }
  if (hasFilter) {
    code << "    filter.prepare(spec);\n";
    code << "    "
            "filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);\n";
  }
  if (hasChorus) {
    code << "    chorus.prepare(spec);\n";
  }
  if (hasTape) {
    code << "    tapeSaturation.prepare(spec);\n";
    code << "    tapeLowpass.prepare(spec);\n";
    code << "    "
            "tapeLowpass.setType(juce::dsp::StateVariableTPTFilterType::"
            "lowpass);\n";
    code << "    tapeLowpass.setCutoffFrequency(8000.0f);\n";
  }

  code << "}\n\n";

  code << "void " << name << "AudioProcessor::releaseResources() {}\n\n";

  // Process block - the main DSP function
  code << "void " << name
       << "AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, "
          "juce::MidiBuffer& midiMessages) {\n";
  code << "    juce::ignoreUnused(midiMessages);\n";
  code << "    juce::ScopedNoDenormals noDenormals;\n\n";
  code << "    // Get parameter values\n";

  for (const auto &ctrl : project.controls) {
    if (ctrl.type == ControlType::Knob ||
        ctrl.type == ControlType::HorizontalSlider ||
        ctrl.type == ControlType::VerticalSlider) {
      code << "    float " << ctrl.parameterName
           << " = apvts.getRawParameterValue(\"" << ctrl.parameterName
           << "\")->load();\n";

      juce::String mod = ctrl.targetDSPModule.trim().toLowerCase();
      juce::String param = ctrl.targetDSPParam.trim().toLowerCase();
      if (mod == "reverb") {
        if (param.contains("size"))
          code << "    reverbParams.roomSize = " << ctrl.parameterName << ";\n";
        else if (param.contains("damp"))
          code << "    reverbParams.damping = " << ctrl.parameterName << ";\n";
        else if (param.contains("wet"))
          code << "    reverbParams.wetLevel = " << ctrl.parameterName << ";\n";
        else if (param.contains("dry"))
          code << "    reverbParams.dryLevel = " << ctrl.parameterName << ";\n";
        else if (param.contains("width"))
          code << "    reverbParams.width = " << ctrl.parameterName << ";\n";
      } else if (mod == "delay") {
        if (param.contains("time"))
          code << "    delayLine.setDelay(" << ctrl.parameterName
               << " * getSampleRate() * 1.5f);\n";
        else if (param.contains("mix"))
          code << "    delayMix = " << ctrl.parameterName << ";\n";
      } else if (mod == "filter") {
        if (param.contains("cut"))
          code << "    filter.setCutoffFrequency(20.0f + " << ctrl.parameterName
               << " * 19980.0f);\n";
        else if (param.contains("res"))
          code << "    filter.setResonance(0.1f + " << ctrl.parameterName
               << " * 2.0f);\n";
      } else if (mod == "chorus") {
        if (param.contains("rate"))
          code << "    chorus.setRate(" << ctrl.parameterName << " * 10.0f);\n";
        else if (param.contains("depth"))
          code << "    chorus.setDepth(" << ctrl.parameterName << ");\n";
        else if (param.contains("mix"))
          code << "    chorus.setMix(" << ctrl.parameterName << ");\n";
      }
    } else if (ctrl.type == ControlType::ToggleButton) {
      code << "    bool " << ctrl.parameterName
           << " = apvts.getRawParameterValue(\"" << ctrl.parameterName
           << "\")->load() > 0.5f;\n";

      juce::String mod = ctrl.targetDSPModule.trim().toLowerCase();
      juce::String param = ctrl.targetDSPParam.trim().toLowerCase();
      if (mod == "reverb" && param == "freeze") {
        code << "    reverbParams.freezeMode = " << ctrl.parameterName
             << " ? 1.0f : 0.0f;\n";
      }
    }
  }

  if (hasReverb) {
    code << "    reverb.setParameters(reverbParams);\n";
  }

  code << "\n    juce::dsp::AudioBlock<float> block(buffer);\n";
  code << "    juce::dsp::ProcessContextReplacing<float> context(block);\n\n";

  // Apply DSP blocks in order
  if (hasTape) {
    code << "    tapeSaturation.process(context);\n";
    code << "    tapeLowpass.process(context);\n";
  }
  if (hasChorus) {
    code << "    chorus.process(context);\n";
  }
  if (hasFilter) {
    code << "    filter.process(context);\n";
  }
  if (hasDelay) {
    code << "    // Simple delay mixing wrapper since DelayLine process() "
            "replaces the block\n";
    code << "    juce::AudioBuffer<float> delayBuffer;\n";
    code << "    delayBuffer.makeCopyOf(buffer);\n";
    code << "    juce::dsp::AudioBlock<float> delayBlock(delayBuffer);\n";
    code << "    juce::dsp::ProcessContextReplacing<float> "
            "delayContext(delayBlock);\n";
    code << "    delayLine.process(delayContext);\n";
    code << "    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {\n";
    code << "        auto* in = buffer.getWritePointer(ch);\n";
    code << "        auto* dIn = delayBuffer.getReadPointer(ch);\n";
    code << "        for (int i = 0; i < buffer.getNumSamples(); ++i) {\n";
    code << "            in[i] = in[i] * (1.0f - delayMix) + dIn[i] * "
            "delayMix;\n";
    code << "        }\n";
    code << "    }\n";
  }
  if (hasReverb) {
    code << "    reverb.process(context);\n";
  }

  code << "}\n\n";

  // Create editor
  code << "juce::AudioProcessorEditor* " << name
       << "AudioProcessor::createEditor() {\n";
  code << "    return new " << name << "AudioProcessorEditor(*this);\n";
  code << "}\n\n";

  // State save/load
  code
      << "void " << name
      << "AudioProcessor::getStateInformation(juce::MemoryBlock& destData) {\n";
  code << "    auto state = apvts.copyState();\n";
  code << "    std::unique_ptr<juce::XmlElement> xml(state.createXml());\n";
  code << "    copyXmlToBinary(*xml, destData);\n";
  code << "}\n\n";

  code << "void " << name
       << "AudioProcessor::setStateInformation(const void* data, int "
          "sizeInBytes) {\n";
  code << "    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, "
          "sizeInBytes));\n";
  code << "    if (xml && xml->hasTagName(apvts.state.getType()))\n";
  code << "        apvts.replaceState(juce::ValueTree::fromXml(*xml));\n";
  code << "}\n\n";

  code << "juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {\n";
  code << "    return new " << name << "AudioProcessor();\n";
  code << "}\n";

  return code;
}

juce::String CodeExporter::generateCMakeLists(const ProjectData &project) {
  juce::String code;
  juce::String name =
      project.pluginName.isEmpty() ? "MyPlugin" : project.pluginName;
  juce::String company = "Plugin Corp.";

  // Derive unique 4-char codes from plugin/company names (VST3 requires unique
  // IDs) Pad/truncate to exactly 4 uppercase alphanumeric chars
  auto makeFourChar = [](const juce::String &s) -> juce::String {
    juce::String clean;
    for (int i = 0; i < s.length() && clean.length() < 4; ++i)
      if (juce::CharacterFunctions::isLetterOrDigit(s[i]))
        clean += juce::String::charToString(
            juce::CharacterFunctions::toUpperCase(s[i]));
    while (clean.length() < 4)
      clean += 'X';
    return clean.substring(0, 4);
  };
  juce::String plugCode = makeFourChar(name);
  juce::String manufCode = makeFourChar(company);

  code << "cmake_minimum_required(VERSION 3.22)\n";
  code << "project(" << name << " VERSION 1.0.0)\n\n";
  code << "set(CMAKE_CXX_STANDARD 17)\n";
  code << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n\n";
  code << "# Add JUCE (absolute path set in VST Designer settings)\n";
  code << "add_subdirectory(\"" << project.jucePath << "\" JUCE_build)\n\n";
  code << "juce_add_plugin(" << name << "\n";
  code << "    COMPANY_NAME \"" << company << "\"\n";
  code << "    PLUGIN_MANUFACTURER_CODE " << manufCode << "\n";
  code << "    PLUGIN_CODE " << plugCode << "\n";
  code << "    FORMATS VST3 AU Standalone\n";
  code << "    PRODUCT_NAME \"" << name << "\")\n\n";
  code << "target_sources(" << name << " PRIVATE\n";
  code << "    Source/PluginProcessor.cpp\n";
  code << "    Source/PluginEditor.cpp\n";
  code << "    Source/PresetManager.cpp)\n\n";
  code << "juce_generate_juce_header(" << name << ")\n\n";
  code << "target_compile_definitions(" << name << " PUBLIC\n";
  code << "    JUCE_WEB_BROWSER=0\n";
  code << "    JUCE_USE_CURL=0\n";
  code << "    JUCE_VST3_CAN_REPLACE_VST2=0)\n\n";
  code << "target_link_libraries(" << name << " PRIVATE\n";
  code << "    juce::juce_audio_utils\n";
  code << "    juce::juce_dsp\n";
  code << "    juce::juce_audio_basics\n";
  code << "    juce::juce_data_structures\n";
  code << "    juce::juce_recommended_config_flags\n";
  code << "    juce::juce_recommended_lto_flags\n";
  code << "    juce::juce_recommended_warning_flags)\n\n";
  code << "# Add binary resources (background image)\n";
  code << "juce_add_binary_data(" << name << "Data SOURCES\n";
  code << "    Resources/background.png)\n\n";
  code << "target_link_libraries(" << name << " PRIVATE " << name << "Data)\n";

  return code;
}

juce::String CodeExporter::getControlTypeName(ControlType type) {
  switch (type) {
  case ControlType::Knob:
    return "Slider";
  case ControlType::HorizontalSlider:
    return "Slider";
  case ControlType::VerticalSlider:
    return "Slider";
  case ControlType::ToggleButton:
    return "ToggleButton";
  case ControlType::TextButton:
    return "TextButton";
  case ControlType::Label:
    return "Label";
  case ControlType::PresetMenu:
    return "ComboBox";
  default:
    return "Component";
  }
}

juce::String
CodeExporter::generateCustomLookAndFeel(const ProjectData &project) {
  juce::String code;

  code << "#pragma once\n";
  code << "#include <juce_gui_basics/juce_gui_basics.h>\n\n";

  // Custom LookAndFeel — filled circle knobs matching VST Designer canvas
  // preview
  code << "class CustomLookAndFeel : public juce::LookAndFeel_V4 {\n";
  code << "public:\n";

  // Rotary Slider
  code << "  void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int "
          "h,\n";
  code << "      float sliderPos, float startAngle, float endAngle,\n";
  code << "      juce::Slider& s) override {\n";
  code << "    auto bounds = juce::Rectangle<int>(x, y, w, "
          "h).toFloat().reduced(10.0f);\n";
  code << "    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) "
          "* 0.4f;\n";
  code << "    if (radius < 5.0f) return;\n";
  code << "    auto cx = bounds.getCentreX(), cy = bounds.getCentreY();\n";
  code << "    float angle = startAngle + sliderPos * (endAngle - "
          "startAngle);\n";
  code << "    auto outerColor = "
          "s.findColour(juce::Slider::rotarySliderOutlineColourId);\n";
  code << "    auto innerColor = "
          "s.findColour(juce::Slider::rotarySliderFillColourId);\n";
  code << "    auto indColor = s.findColour(juce::Slider::thumbColourId);\n\n";

  code << "    // Outer ring\n";
  code << "    g.setColour(outerColor);\n";
  code << "    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * "
          "2.0f);\n";
  code << "    // Inner circle\n";
  code << "    float innerRadius = radius * 0.8f;\n";
  code << "    g.setColour(innerColor);\n";
  code << "    g.fillEllipse(cx - innerRadius, cy - innerRadius, innerRadius * "
          "2.0f, innerRadius * 2.0f);\n";
  code << "    // Indicator line\n";
  code << "    juce::Path p;\n";
  code << "    float indLen = radius * 0.6f;\n";
  code << "    p.addRectangle(-1.5f, -radius, 3.0f, indLen);\n";
  code << "    "
          "p.applyTransform(juce::AffineTransform::rotation(angle).translated("
          "cx, cy));\n";
  code << "    g.setColour(indColor);\n";
  code << "    g.fillPath(p);\n";
  code << "  }\n\n";

  // Linear Slider — pixel-perfect match to VSTDesigner canvas preview
  code << "  void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int "
          "h,\n";
  code << "      float sliderPos, float minSliderPos, float maxSliderPos,\n";
  code << "      const juce::Slider::SliderStyle style, juce::Slider& s) "
          "override {\n";
  code << "    juce::ignoreUnused(minSliderPos, maxSliderPos);\n";
  code << "    auto tkW = 6.0f;\n";
  code << "    auto thumbSz = 18.0f;\n";
  code << "    auto outerColor = "
          "s.findColour(juce::Slider::rotarySliderOutlineColourId);\n";
  code << "    auto indColor = s.findColour(juce::Slider::thumbColourId);\n\n";

  // Vertical slider (track + thumb going bottom-to-top)
  code << "    if (style == juce::Slider::LinearVertical) {\n";
  code << "      float tkX = x + (w - tkW) * 0.5f;\n";
  code << "      g.setColour(outerColor.darker(0.6f));\n";
  code << "      g.fillRect(tkX, (float)y, tkW, (float)h);\n";
  code << "      // sliderPos is the pixel Y of the thumb — filled from there "
          "to bottom\n";
  code << "      float fillY = sliderPos;\n";
  code << "      float fillH = (y + h) - sliderPos;\n";
  code << "      g.setColour(outerColor);\n";
  code << "      g.fillRect(tkX, fillY, tkW, fillH);\n";
  code << "      float tX = x + (w - thumbSz) * 0.5f;\n";
  code << "      float tY = sliderPos - thumbSz * 0.5f;\n";
  code << "      g.setColour(indColor);\n";
  code << "      g.fillRect(tX, tY, thumbSz, thumbSz);\n";
  code << "    } else if (style == juce::Slider::LinearHorizontal) {\n";
  code << "      float tkY = y + (h - tkW) * 0.5f;\n";
  code << "      g.setColour(outerColor.darker(0.6f));\n";
  code << "      g.fillRect((float)x, tkY, (float)w, tkW);\n";
  code << "      // sliderPos is the pixel X of the thumb — filled from left "
          "to there\n";
  code << "      float fillW = sliderPos - x;\n";
  code << "      g.setColour(outerColor);\n";
  code << "      g.fillRect((float)x, tkY, fillW, tkW);\n";
  code << "      float tX = sliderPos - thumbSz * 0.5f;\n";
  code << "      float tY = y + (h - thumbSz) * 0.5f;\n";
  code << "      g.setColour(indColor);\n";
  code << "      g.fillRect(tX, tY, thumbSz, thumbSz);\n";
  code << "    }\n";
  code << "  }\n\n";

  // Toggle Button — reads correct ToggleButton colour IDs that we actually set
  code << "  void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b,\n";
  code << "      bool, bool) override {\n";
  code << "    auto bounds = b.getLocalBounds().toFloat();\n";
  code << "    bool isOn = b.getToggleState();\n";
  // Use ToggleButton colour IDs (not TextButton) — these are what we set in the
  // constructor
  code << "    auto onColor  = "
          "b.findColour(juce::ToggleButton::tickColourId);\n";
  code << "    auto offColor = "
          "b.findColour(juce::ToggleButton::tickDisabledColourId);\n";
  code << "    auto bgColor  = isOn ? onColor : offColor;\n\n";
  code << "    float rad = 6.0f;\n";
  code << "    float bor = 3.0f;\n";
  code << "    g.setColour(bgColor.darker(0.4f));\n";
  code << "    g.fillRoundedRectangle(bounds, rad);\n";
  code << "    g.setColour(bgColor);\n";
  code << "    g.fillRoundedRectangle(bounds.reduced(bor), rad - 2.0f);\n";
  code << "    g.setColour(juce::Colours::white.withAlpha(isOn ? 1.0f : "
          "0.6f));\n";
  code << "    g.setFont(juce::FontOptions().withHeight(12.0f));\n";
  code << "    g.drawText(b.getButtonText(), bounds.toNearestInt(), "
          "juce::Justification::centred, true);\n";
  code << "  }\n\n";

  // TextButton — custom draw matching VSTDesigner preview
  code << "  void drawButtonBackground(juce::Graphics& g, juce::Button& b,\n";
  code << "      const juce::Colour&, bool isMouseOver, bool isButtonDown) "
          "override {\n";
  code << "    auto bounds = b.getLocalBounds().toFloat();\n";
  code << "    bool isOn = b.getToggleState();\n";
  code << "    auto baseColor = isOn\n";
  code << "        ? b.findColour(juce::TextButton::buttonOnColourId)\n";
  code << "        : b.findColour(juce::TextButton::buttonColourId);\n";
  code << "    if (isMouseOver) baseColor = baseColor.brighter(0.15f);\n";
  code << "    if (isButtonDown) baseColor = baseColor.darker(0.2f);\n";
  code << "    float rad = 6.0f;\n";
  code << "    g.setColour(baseColor.darker(0.4f));\n";
  code << "    g.fillRoundedRectangle(bounds, rad);\n";
  code << "    g.setColour(baseColor);\n";
  code << "    g.fillRoundedRectangle(bounds.reduced(2.0f), rad - 1.0f);\n";
  code << "  }\n\n";

  code << "  void drawButtonText(juce::Graphics& g, juce::TextButton& b,\n";
  code << "      bool, bool) override {\n";
  code << "    "
          "g.setFont(juce::FontOptions().withHeight(13.0f)."
          "withStyle(\"Bold\"));\n";
  code << "    g.setColour(b.findColour(juce::TextButton::textColourOffId));\n";
  code << "    g.drawText(b.getButtonText(), b.getLocalBounds(),\n";
  code << "               juce::Justification::centred, true);\n";
  code << "  }\n\n";

  // ComboBox
  code << "  void drawComboBox(juce::Graphics& g, int w, int h, bool,\n";
  code << "      int, int, int, int, juce::ComboBox& b) override {\n";
  code << "    auto bounds = juce::Rectangle<int>(0, 0, w, h).toFloat();\n";
  code
      << "    g.setColour(b.findColour(juce::ComboBox::backgroundColourId));\n";
  code << "    g.fillRoundedRectangle(bounds, 8.0f);\n";
  code << "    float lx = bounds.getRight() - 30.0f;\n";
  code << "    g.setColour(juce::Colours::white.withAlpha(0.5f));\n";
  code << "    g.drawLine(lx, bounds.getY() + 8.0f, lx, bounds.getBottom() - "
          "8.0f, 1.0f);\n";
  code << "  }\n";

  code << "};\n\n";

  return code;
}

bool CodeExporter::exportFullProject(const ProjectData &project,
                                     const juce::File &folder) {
  juce::String name =
      project.pluginName.isEmpty() ? "MyPlugin" : project.pluginName;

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

  // Use custom AI-generated DSP files if loaded, otherwise generate stubs
  if (project.customProcessorCppPath.isNotEmpty()) {
    juce::File customCpp(project.customProcessorCppPath);
    juce::File customH(project.customProcessorHPath);

    if (customCpp.existsAsFile()) {
      juce::String cppContent = customCpp.loadFileAsString();
      // Fix custom DSP files that might include their original header instead
      // of the generated one
      juce::String oldHeaderInc = "#include \"" + customH.getFileName() + "\"";
      cppContent =
          cppContent.replace(oldHeaderInc, "#include \"PluginProcessor.h\"");
      // Also catch the specific previous case where it was hardcoded just in
      // case
      cppContent = cppContent.replace("#include \"LOFIVERB_DSP.h\"",
                                      "#include \"PluginProcessor.h\"");
      // And the editor header just in case they included it explicitly
      cppContent = cppContent.replace("#include \"LOFIVERB_Editor.h\"",
                                      "#include \"PluginEditor.h\"");

      // Fix class names in the cpp file to match project plugin name
      if (project.customProcessorHPath.isNotEmpty() && customH.existsAsFile()) {
        std::string cppStr = cppContent.toStdString();
        cppStr = std::regex_replace(
            cppStr, std::regex("\\b[a-zA-Z0-9_]+AudioProcessorEditor\\b"),
            project.pluginName.toStdString() + "AudioProcessorEditor");
        cppStr = std::regex_replace(
            cppStr, std::regex("\\b[a-zA-Z0-9_]+AudioProcessor\\b"),
            project.pluginName.toStdString() + "AudioProcessor");
        cppContent = juce::String(cppStr);
      }

      success &= sourceFolder.getChildFile("PluginProcessor.cpp")
                     .replaceWithText(cppContent);
    } else {
      // Fallback to stub if file no longer exists
      success &= sourceFolder.getChildFile("PluginProcessor.cpp")
                     .replaceWithText(generatePluginProcessorCpp(project));
    }

    if (project.customProcessorHPath.isNotEmpty() && customH.existsAsFile()) {
      juce::String hContent = customH.loadFileAsString();
      // Fix the actual class name to avoid compiler getting confused if they
      // manually named it
      std::string hStr = hContent.toStdString();
      hStr = std::regex_replace(
          hStr, std::regex("\\b[a-zA-Z0-9_]+AudioProcessorEditor\\b"),
          project.pluginName.toStdString() + "AudioProcessorEditor");
      hStr = std::regex_replace(
          hStr, std::regex("\\b[a-zA-Z0-9_]+AudioProcessor\\b"),
          project.pluginName.toStdString() + "AudioProcessor");
      hContent = juce::String(hStr);

      success &= sourceFolder.getChildFile("PluginProcessor.h")
                     .replaceWithText(hContent);
    } else {
      success &= sourceFolder.getChildFile("PluginProcessor.h")
                     .replaceWithText(generatePluginProcessorH(project));
    }
  } else {
    // No custom DSP - generate stubs with TODO placeholders
    success &= sourceFolder.getChildFile("PluginProcessor.h")
                   .replaceWithText(generatePluginProcessorH(project));
    success &= sourceFolder.getChildFile("PluginProcessor.cpp")
                   .replaceWithText(generatePluginProcessorCpp(project));
  }
  success &= sourceFolder.getChildFile("PluginEditor.h")
                 .replaceWithText(generatePluginEditorH(project));
  success &= sourceFolder.getChildFile("PluginEditor.cpp")
                 .replaceWithText(generatePluginEditorCpp(project));
  success &= sourceFolder.getChildFile("CustomLookAndFeel.h")
                 .replaceWithText(generateCustomLookAndFeel(project));

  success &= sourceFolder.getChildFile("PresetManager.h")
                 .replaceWithText(generatePresetManagerH());
  success &= sourceFolder.getChildFile("PresetManager.cpp")
                 .replaceWithText(generatePresetManagerCpp());

  // Generate CMakeLists.txt
  success &= projectFolder.getChildFile("CMakeLists.txt")
                 .replaceWithText(generateCMakeLists(project));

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
    juce::Image placeholder(juce::Image::RGB, project.canvasWidth,
                            project.canvasHeight, true);
    juce::Graphics g(placeholder);
    g.fillAll(project.canvasBackgroundColour);

    juce::PNGImageFormat png;
    juce::FileOutputStream stream(
        resourcesFolder.getChildFile("background.png"));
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
  readme << "  - Presets stored in: `~/Library/Application "
            "Support/VSTDesigner/Presets/"
         << name << "/`\n";
  readme << "  - Built-in presets: Init, Clean, Warm\n";
  readme << "  - Click arrows to cycle through presets\n";
  readme << "  - Click heart to favorite/unfavorite\n";
  readme << "  - Click save icon to save current state\n\n";

  readme << "## Parameters\n\n";

  for (const auto &ctrl : project.controls) {
    if (ctrl.type == ControlType::Knob ||
        ctrl.type == ControlType::HorizontalSlider ||
        ctrl.type == ControlType::VerticalSlider ||
        ctrl.type == ControlType::ToggleButton) {
      readme << "- **" << ctrl.parameterName << "**: " << ctrl.labelText
             << "\n";
    }
  }

  success &= projectFolder.getChildFile("README.md").replaceWithText(readme);

  return success;
}

juce::String
CodeExporter::generatePluginEditorCode(const ProjectData &project) {
  juce::String code;
  juce::String name =
      project.pluginName.isEmpty() ? "MyPlugin" : project.pluginName;

  code << "#include \"PluginEditor.h\"\n\n";
  code << name << "AudioProcessorEditor::" << name << "AudioProcessorEditor("
       << name << "AudioProcessor& p)\n";
  code << "    : AudioProcessorEditor(&p), audioProcessor(p)\n";
  code << "{\n";
  code << "    setSize(" << project.canvasWidth << ", " << project.canvasHeight
       << ");\n\n";

  // Generate knob setup code for each control
  for (const auto &ctrl : project.controls) {
    if (ctrl.type == ControlType::Knob ||
        ctrl.type == ControlType::HorizontalSlider ||
        ctrl.type == ControlType::VerticalSlider) {

      juce::String paramName =
          ctrl.labelText.toLowerCase().replaceCharacter(' ', '_');
      if (paramName.isEmpty())
        paramName = ctrl.id;

      code << "    // " << ctrl.labelText << "\n";
      code << "    " << ctrl.id << ".setSliderStyle(juce::Slider::";
      code << getSliderStyleName(ctrl.type) << ");\n";
      code << "    " << ctrl.id
           << ".setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 15);\n";
      code << "    " << ctrl.id
           << ".setColour(juce::Slider::rotarySliderFillColourId, juce::Colour("
           << colourToHex(ctrl.knobIndicatorColour) << "));\n";
      code << "    " << ctrl.id
           << ".setColour(juce::Slider::rotarySliderOutlineColourId, "
              "juce::Colour("
           << colourToHex(ctrl.knobOuterColour) << "));\n";
      code << "    addAndMakeVisible(" << ctrl.id << ");\n\n";
    }
  }

  code << "}\n\n";

  code << name << "AudioProcessorEditor::~" << name
       << "AudioProcessorEditor() {}\n\n";

  // Paint method
  code << "void " << name << "AudioProcessorEditor::paint(juce::Graphics& g)\n";
  code << "{\n";
  code << "    g.fillAll(juce::Colour("
       << colourToHex(project.canvasBackgroundColour) << "));\n";
  code << "}\n\n";

  // Resized method
  code << "void " << name << "AudioProcessorEditor::resized()\n";
  code << "{\n";

  for (const auto &ctrl : project.controls) {
    code << "    " << ctrl.id << ".setBounds(" << ctrl.bounds.getX() << ", "
         << ctrl.bounds.getY() << ", " << ctrl.bounds.getWidth() << ", "
         << ctrl.bounds.getHeight() << ");\n";
  }

  code << "}\n";

  return code;
}

juce::String CodeExporter::generatePresetManagerH() {
  return R"(#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

// Single preset data - stores all parameter values
struct PresetData {
  juce::String name;
  juce::String author;
  juce::String category;
  juce::int64 timestamp;
  bool isFavorite = false;

  // Parameter values - map of parameterID -> value
  std::map<juce::String, float> parameterValues;

  juce::var toVar() const {
    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
    obj->setProperty("name", name);
    obj->setProperty("author", author);
    obj->setProperty("category", category);
    obj->setProperty("timestamp", (int)timestamp);
    obj->setProperty("isFavorite", isFavorite);

    juce::DynamicObject::Ptr params = new juce::DynamicObject();
    for (const auto &pair : parameterValues) {
      params->setProperty(pair.first, pair.second);
    }
    obj->setProperty("parameters", juce::var(params.get()));

    return juce::var(obj.get());
  }

  static PresetData fromVar(const juce::var &v) {
    PresetData data;
    if (auto *obj = v.getDynamicObject()) {
      data.name = obj->getProperty("name").toString();
      data.author = obj->getProperty("author").toString();
      data.category = obj->getProperty("category").toString();
      data.timestamp = (juce::int64)obj->getProperty("timestamp");
      data.isFavorite = obj->getProperty("isFavorite");

      if (auto *params = obj->getProperty("parameters").getDynamicObject()) {
        for (const auto &prop : params->getProperties()) {
          data.parameterValues[prop.name.toString()] = (float)prop.value;
        }
      }
    }
    return data;
  }
};

// Manages presets for a plugin
class PresetManager {
public:
  PresetManager(const juce::String &pluginName);

  // Load all presets from disk
  void loadPresets();

  // Save current state as new preset
  bool savePreset(const juce::String &name,
                  const std::map<juce::String, float> &params);

  // Load preset by index
  bool loadPreset(int index);

  // Delete preset
  bool deletePreset(int index);

  // Navigate presets
  void nextPreset();
  void previousPreset();

  // Favorites
  void toggleFavorite(int index);
  bool isFavorite(int index) const;

  // Getters
  int getCurrentPresetIndex() const { return currentPresetIndex; }
  juce::String getCurrentPresetName() const;
  int getNumPresets() const { return (int)presets.size(); }
  PresetData getPreset(int index) const;
  std::vector<PresetData> getFavorites() const;

  // Callbacks
  std::function<void(const std::map<juce::String, float> &)> onPresetLoaded;
  std::function<void()> onPresetsChanged;

private:
  juce::String pluginName;
  juce::File presetDirectory;
  std::vector<PresetData> presets;
  int currentPresetIndex = 0;

  void createBuiltInPresets();
  void saveFavoritesList();
  void loadFavoritesList();
};
)";
}

juce::String CodeExporter::generatePresetManagerCpp() {
  return R"(#include "PresetManager.h"

PresetManager::PresetManager(const juce::String& name)
    : pluginName(name) {
    // Set up preset directory: ~/Library/Application Support/VSTDesigner/Presets/[PluginName]/
    presetDirectory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("VSTDesigner")
        .getChildFile("Presets")
        .getChildFile(pluginName);

    if (!presetDirectory.exists())
        presetDirectory.createDirectory();

    loadPresets();

    // Create built-in presets if none exist
    if (presets.empty()) {
        createBuiltInPresets();
    }
}

void PresetManager::loadPresets() {
    presets.clear();

    // Load all .preset files from directory
    auto presetFiles = presetDirectory.findChildFiles(juce::File::findFiles, false, "*.preset");

    for (const auto& file : presetFiles) {
        auto json = juce::JSON::parse(file);
        if (json.isObject()) {
            presets.push_back(PresetData::fromVar(json));
        }
    }

    // Load favorites list
    loadFavoritesList();

    // Sort by name
    std::sort(presets.begin(), presets.end(), [](const PresetData& a, const PresetData& b) {
        return a.name < b.name;
    });

    if (onPresetsChanged)
        onPresetsChanged();
}

bool PresetManager::savePreset(const juce::String& name, const std::map<juce::String, float>& params) {
    PresetData preset;
    preset.name = name;
    preset.author = "User";
    preset.category = "User";
    preset.timestamp = juce::Time::currentTimeMillis();
    preset.parameterValues = params;

    // Save to file
    juce::File presetFile = presetDirectory.getChildFile(name + ".preset");
    juce::String json = juce::JSON::toString(preset.toVar());

    if (presetFile.replaceWithText(json)) {
        // Add to list
        presets.push_back(preset);

        // Sort by name
        std::sort(presets.begin(), presets.end(), [](const PresetData& a, const PresetData& b) {
            return a.name < b.name;
        });

        // Update current index to point to new preset
        for (size_t i = 0; i < presets.size(); ++i) {
            if (presets[i].name == name) {
                currentPresetIndex = (int)i;
                break;
            }
        }

        if (onPresetsChanged)
            onPresetsChanged();

        return true;
    }

    return false;
}

bool PresetManager::loadPreset(int index) {
    if (index < 0 || index >= (int)presets.size())
        return false;

    currentPresetIndex = index;

    if (onPresetLoaded) {
        onPresetLoaded(presets[index].parameterValues);
    }

    return true;
}

bool PresetManager::deletePreset(int index) {
    if (index < 0 || index >= (int)presets.size())
        return false;

    // Don't delete built-in presets
    if (presets[index].category == "Factory")
        return false;

    // Delete file
    juce::File presetFile = presetDirectory.getChildFile(presets[index].name + ".preset");
    presetFile.deleteFile();

    // Remove from list
    presets.erase(presets.begin() + index);

    // Adjust current index
    if (currentPresetIndex >= (int)presets.size())
        currentPresetIndex = juce::jmax(0, (int)presets.size() - 1);

    if (onPresetsChanged)
        onPresetsChanged();

    return true;
}

void PresetManager::nextPreset() {
    if (presets.empty()) return;

    currentPresetIndex = (currentPresetIndex + 1) % (int)presets.size();
    loadPreset(currentPresetIndex);
}

void PresetManager::previousPreset() {
    if (presets.empty()) return;

    currentPresetIndex--;
    if (currentPresetIndex < 0)
        currentPresetIndex = (int)presets.size() - 1;

    loadPreset(currentPresetIndex);
}

void PresetManager::toggleFavorite(int index) {
    if (index < 0 || index >= (int)presets.size())
        return;

    presets[index].isFavorite = !presets[index].isFavorite;

    // Update the file
    juce::File presetFile = presetDirectory.getChildFile(presets[index].name + ".preset");
    presetFile.replaceWithText(juce::JSON::toString(presets[index].toVar()));

    saveFavoritesList();

    if (onPresetsChanged)
        onPresetsChanged();
}

bool PresetManager::isFavorite(int index) const {
    if (index < 0 || index >= (int)presets.size())
        return false;
    return presets[index].isFavorite;
}

juce::String PresetManager::getCurrentPresetName() const {
    if (currentPresetIndex >= 0 && currentPresetIndex < (int)presets.size())
        return presets[currentPresetIndex].name;
    return "Init";
}

PresetData PresetManager::getPreset(int index) const {
    if (index >= 0 && index < (int)presets.size())
        return presets[index];
    return PresetData();
}

std::vector<PresetData> PresetManager::getFavorites() const {
    std::vector<PresetData> favorites;
    for (const auto& preset : presets) {
        if (preset.isFavorite)
            favorites.push_back(preset);
    }
    return favorites;
}

void PresetManager::createBuiltInPresets() {
    // Init preset - all parameters at default
    PresetData init;
    init.name = "Init";
    init.author = "Factory";
    init.category = "Factory";
    init.timestamp = juce::Time::currentTimeMillis();

    // Clean preset - minimal effect
    PresetData clean;
    clean.name = "Clean";
    clean.author = "Factory";
    clean.category = "Factory";
    clean.timestamp = juce::Time::currentTimeMillis();

    // Warm preset - gentle warmth
    PresetData warm;
    warm.name = "Warm";
    warm.author = "Factory";
    warm.category = "Factory";
    warm.timestamp = juce::Time::currentTimeMillis();

    // Save to disk
    juce::File initFile = presetDirectory.getChildFile("Init.preset");
    initFile.replaceWithText(juce::JSON::toString(init.toVar()));

    juce::File cleanFile = presetDirectory.getChildFile("Clean.preset");
    cleanFile.replaceWithText(juce::JSON::toString(clean.toVar()));

    juce::File warmFile = presetDirectory.getChildFile("Warm.preset");
    warmFile.replaceWithText(juce::JSON::toString(warm.toVar()));

    // Load them
    loadPresets();
}

void PresetManager::saveFavoritesList() {
    juce::File favoritesFile = presetDirectory.getChildFile("favorites.json");

    juce::Array<juce::var> favoriteNames;
    for (const auto& preset : presets) {
        if (preset.isFavorite)
            favoriteNames.add(preset.name);
    }

    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
    obj->setProperty("favorites", favoriteNames);

    favoritesFile.replaceWithText(juce::JSON::toString(juce::var(obj.get())));
}

void PresetManager::loadFavoritesList() {
    juce::File favoritesFile = presetDirectory.getChildFile("favorites.json");

    if (!favoritesFile.existsAsFile())
        return;

    auto json = juce::JSON::parse(favoritesFile);
    if (!json.isObject())
        return;

    auto* obj = json.getDynamicObject();
    if (auto* arr = obj->getProperty("favorites").getArray()) {
        for (const auto& v : *arr) {
            juce::String favName = v.toString();
            for (auto& preset : presets) {
                if (preset.name == favName) {
                    preset.isFavorite = true;
                    break;
                }
            }
        }
    }
}
)";
}
