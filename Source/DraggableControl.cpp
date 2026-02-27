#include "DraggableControl.h"

DraggableControl::DraggableControl(const ControlData &data)
    : controlData(data) {
  setBounds(controlData.bounds);

  // Load knob image if path is set
  if (!controlData.knobImagePath.isEmpty() &&
      !controlData.knobImagePath.startsWith("__")) {
    juce::File imgFile(controlData.knobImagePath);
    if (imgFile.existsAsFile()) {
      knobImage = juce::ImageFileFormat::loadFrom(imgFile);
    }
  }
}

void DraggableControl::paint(juce::Graphics &g) {
  auto bounds = getLocalBounds().toFloat();
  if (bounds.isEmpty() || bounds.getWidth() < 1 || bounds.getHeight() < 1)
    return;

  // Draw selection highlight based on control type
  if (selected) {
    g.setColour(juce::Colour(0xff4a9eff));

    // For sliders, draw selection around actual visual track size, not full
    // bounds
    if (controlData.type == ControlType::HorizontalSlider ||
        controlData.type == ControlType::VerticalSlider) {
      float lengthPercent =
          juce::jlimit(10.0f, 100.0f, controlData.trackLength) / 100.0f;

      if (controlData.type == ControlType::HorizontalSlider) {
        // Horizontal slider - selection matches track width
        float trackWidth = bounds.getWidth() * lengthPercent;
        float xOffset = (bounds.getWidth() - trackWidth) / 2.0f;
        auto selectionBounds =
            juce::Rectangle<float>(bounds.getX() + xOffset, bounds.getY(),
                                   trackWidth, bounds.getHeight());
        g.drawRect(selectionBounds, 2.0f);
      } else {
        // Vertical slider - selection matches track height
        float trackHeight = bounds.getHeight() * lengthPercent;
        float yOffset = (bounds.getHeight() - trackHeight) / 2.0f;
        auto selectionBounds =
            juce::Rectangle<float>(bounds.getX(), bounds.getY() + yOffset,
                                   bounds.getWidth(), trackHeight);
        g.drawRect(selectionBounds, 2.0f);
      }
    } else {
      // For all other controls, use full bounds
      g.drawRect(bounds, 2.0f);
    }
  }

  auto innerBounds = bounds.reduced(4);
  if (innerBounds.isEmpty() || innerBounds.getWidth() < 1 ||
      innerBounds.getHeight() < 1)
    return;

  // Draw based on control type
  switch (controlData.type) {
  case ControlType::Knob:
    drawKnob(g, innerBounds);
    break;
  case ControlType::HorizontalSlider:
    drawSlider(g, innerBounds, true);
    break;
  case ControlType::VerticalSlider:
    drawSlider(g, innerBounds, false);
    break;
  case ControlType::ToggleButton:
    drawButton(g, innerBounds, true);
    break;
  case ControlType::TextButton:
    drawButton(g, innerBounds, false);
    break;
  case ControlType::Label:
    drawLabel(g, innerBounds);
    break;
  case ControlType::PresetMenu:
    drawPresetMenu(g, innerBounds);
    break;
  default:
    break;
  }
}

void DraggableControl::drawKnob(juce::Graphics &g,
                                juce::Rectangle<float> bounds) {
  if (bounds.isEmpty() || bounds.getWidth() < 10 || bounds.getHeight() < 10)
    return;

  if (knobImage.isValid()) {
    g.drawImage(knobImage, bounds, juce::RectanglePlacement::centred);
  } else {
    // Use custom colors from controlData
    juce::Colour outer = controlData.knobOuterColour;
    juce::Colour inner = controlData.knobInnerColour;
    juce::Colour indicator = controlData.knobIndicatorColour;

    auto centre = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;
    if (radius < 5.0f)
      return;

    // Outer ring
    g.setColour(outer);
    g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2, radius * 2);

    // Inner circle
    g.setColour(inner);
    g.fillEllipse(centre.x - radius * 0.8f, centre.y - radius * 0.8f,
                  radius * 1.6f, radius * 1.6f);

    // Indicator line
    float angle =
        -juce::MathConstants<float>::pi * 0.75f +
        (controlData.liveValue * juce::MathConstants<float>::pi * 1.5f);
    float endX = centre.x + std::sin(angle) * radius * 0.6f;
    float endY = centre.y - std::cos(angle) * radius * 0.6f;
    g.setColour(indicator);
    g.drawLine(centre.x, centre.y, endX, endY, 3.0f);
  }

  // Label below - only if there's room
  if (bounds.getHeight() > 30.0f) {
    juce::Colour textCol = controlData.textColour.getAlpha() > 0
                               ? controlData.textColour
                               : juce::Colours::white;
    g.setColour(textCol);
    float fontSize = juce::jmax(8.0f, juce::jmin(controlData.fontSize, 16.0f));
    g.setFont(juce::FontOptions(fontSize));
    juce::String text = controlData.labelText;
    if (text.isNotEmpty()) {
      juce::Rectangle<int> labelRect((int)bounds.getX(),
                                     (int)(bounds.getBottom() - 18),
                                     (int)bounds.getWidth(), 18);
      g.drawText(text, labelRect, juce::Justification::centred, false);
    }
  }
}

void DraggableControl::drawSlider(juce::Graphics &g,
                                  juce::Rectangle<float> bounds,
                                  bool horizontal) {
  if (bounds.isEmpty() || bounds.getWidth() < 10 || bounds.getHeight() < 10)
    return;

  // Use control's colors for slider
  juce::Colour trackCol = controlData.knobInnerColour;
  juce::Colour thumbCol = controlData.knobIndicatorColour;
  juce::Colour outerCol = controlData.knobOuterColour;

  // Track style: 0=rounded, 1=square
  float cornerRadius = controlData.trackStyle == 0 ? 4.0f : 0.0f;

  // Calculate track length based on trackLength parameter (0-100%)
  float lengthPercent =
      juce::jlimit(10.0f, 100.0f, controlData.trackLength) / 100.0f;

  // Track
  g.setColour(trackCol);
  if (horizontal) {
    // Center the track horizontally based on trackLength
    float fullWidth = bounds.getWidth();
    float trackWidth = fullWidth * lengthPercent;
    float xOffset = (fullWidth - trackWidth) / 2.0f;

    auto trackBounds = juce::Rectangle<float>(
        bounds.getX() + xOffset, bounds.getY(), trackWidth, bounds.getHeight());
    auto track = trackBounds.reduced(0, trackBounds.getHeight() * 0.35f);

    if (track.getHeight() > 2) {
      if (controlData.trackStyle == 0)
        g.fillRoundedRectangle(track, cornerRadius);
      else
        g.fillRect(track);
    }

    // Thumb based on style
    float thumbX =
        trackBounds.getX() + trackBounds.getWidth() * controlData.liveValue;
    float thumbY = track.getCentreY();
    drawThumb(g, thumbX, thumbY, thumbCol, outerCol, controlData.thumbStyle,
              true);

    // Label below track
    juce::Colour sliderTextCol = controlData.textColour.getAlpha() > 0
                                     ? controlData.textColour
                                     : juce::Colours::white;
    g.setColour(sliderTextCol);
    float sliderFontSize =
        juce::jmax(8.0f, juce::jmin(controlData.fontSize, 14.0f));
    g.setFont(juce::FontOptions(sliderFontSize));
    juce::String sliderText = controlData.labelText;
    if (sliderText.isNotEmpty()) {
      auto labelBounds =
          juce::Rectangle<int>((int)bounds.getX(), (int)bounds.getBottom() - 16,
                               (int)bounds.getWidth(), 16);
      g.drawText(sliderText, labelBounds, juce::Justification::centred, false);
    }
  } else {
    // Center the track vertically based on trackLength
    float fullHeight = bounds.getHeight();
    float trackHeight = fullHeight * lengthPercent;
    float yOffset = (fullHeight - trackHeight) / 2.0f;

    auto trackBounds = juce::Rectangle<float>(
        bounds.getX(), bounds.getY() + yOffset, bounds.getWidth(), trackHeight);
    auto track = trackBounds.reduced(trackBounds.getWidth() * 0.35f, 0);

    if (controlData.trackStyle == 0)
      g.fillRoundedRectangle(track, cornerRadius);
    else
      g.fillRect(track);

    // Thumb based on style
    float thumbX = track.getCentreX();
    float thumbY = trackBounds.getY() +
                   trackBounds.getHeight() * (1.0f - controlData.liveValue);
    drawThumb(g, thumbX, thumbY, thumbCol, outerCol, controlData.thumbStyle,
              false);

    // Label below slider
    juce::Colour sliderTextCol = controlData.textColour.getAlpha() > 0
                                     ? controlData.textColour
                                     : juce::Colours::white;
    g.setColour(sliderTextCol);
    float sliderFontSize =
        juce::jmax(8.0f, juce::jmin(controlData.fontSize, 14.0f));
    g.setFont(juce::FontOptions(sliderFontSize));
    juce::String sliderText = controlData.labelText;
    if (sliderText.isNotEmpty()) {
      auto labelBounds =
          juce::Rectangle<int>((int)bounds.getX(), (int)bounds.getBottom() - 16,
                               (int)bounds.getWidth(), 16);
      g.drawText(sliderText, labelBounds, juce::Justification::centred, false);
    }
  }
}

void DraggableControl::drawButton(juce::Graphics &g,
                                  juce::Rectangle<float> bounds, bool toggle) {
  if (bounds.isEmpty() || bounds.getWidth() < 10 || bounds.getHeight() < 10)
    return;

  // Use ON or OFF colors based on previewOn state or liveValue depending on
  // mode
  bool isLiveOn =
      editMode ? controlData.previewOn : (controlData.liveValue > 0.5f);
  juce::Colour outer =
      isLiveOn ? controlData.onOuterColour : controlData.knobOuterColour;
  juce::Colour inner =
      isLiveOn ? controlData.onInnerColour : controlData.knobInnerColour;
  juce::Colour indicator = isLiveOn ? controlData.onIndicatorColour
                                    : controlData.knobIndicatorColour;

  if (toggle) {
    // Toggle button - shape based on buttonShape setting
    auto centre = bounds.getCentre();
    float size = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;

    switch (controlData.buttonShape) {
    case 0: // Circle
    default:
      g.setColour(outer);
      g.fillEllipse(centre.x - size, centre.y - size, size * 2, size * 2);
      g.setColour(inner);
      g.fillEllipse(centre.x - size * 0.7f, centre.y - size * 0.7f, size * 1.4f,
                    size * 1.4f);
      g.setColour(indicator);
      g.fillEllipse(centre.x - size * 0.3f, centre.y - size * 0.3f, size * 0.6f,
                    size * 0.6f);
      break;
    case 1: // Square
      g.setColour(outer);
      g.fillRect(centre.x - size, centre.y - size, size * 2, size * 2);
      g.setColour(inner);
      g.fillRect(centre.x - size * 0.75f, centre.y - size * 0.75f, size * 1.5f,
                 size * 1.5f);
      g.setColour(indicator);
      g.fillRect(centre.x - size * 0.35f, centre.y - size * 0.35f, size * 0.7f,
                 size * 0.7f);
      break;
    case 2: // Rectangle (wide)
      g.setColour(outer);
      g.fillRoundedRectangle(centre.x - size * 1.5f, centre.y - size * 0.6f,
                             size * 3, size * 1.2f, 4.0f);
      g.setColour(inner);
      g.fillRoundedRectangle(centre.x - size * 1.3f, centre.y - size * 0.4f,
                             size * 2.6f, size * 0.8f, 3.0f);
      g.setColour(indicator);
      g.fillRoundedRectangle(centre.x - size * 0.5f, centre.y - size * 0.2f,
                             size, size * 0.4f, 2.0f);
      break;
    }
  } else {
    // Text button - rectangular with text
    // Use outer for background, inner for fill area, indicator for border
    g.setColour(outer);
    g.fillRoundedRectangle(bounds, 6.0f);

    // Inner fill
    auto innerBounds = bounds.reduced(3.0f);
    g.setColour(inner);
    g.fillRoundedRectangle(innerBounds, 4.0f);

    // Border/accent
    g.setColour(indicator);
    g.drawRoundedRectangle(bounds, 6.0f, 2.0f);

    // Text
    juce::Colour btnTextCol = controlData.textColour.getAlpha() > 0
                                  ? controlData.textColour
                                  : juce::Colours::white;
    g.setColour(btnTextCol);
    float btnFontSize =
        juce::jmax(10.0f, juce::jmin(controlData.fontSize, 16.0f));
    g.setFont(juce::FontOptions(btnFontSize));
    juce::String btnText = controlData.labelText;
    if (btnText.isNotEmpty())
      g.drawText(btnText, bounds.toNearestInt(), juce::Justification::centred,
                 false);
  }
}

void DraggableControl::drawThumb(juce::Graphics &g, float x, float y,
                                 juce::Colour fill, juce::Colour outline,
                                 int style, bool isHorizontalSlider) {
  float size = 14.0f;

  switch (style) {
  case 0: // Circle - no line
  default:
    g.setColour(outline);
    g.fillEllipse(x - size / 2 - 1, y - size / 2 - 1, size + 2, size + 2);
    g.setColour(fill);
    g.fillEllipse(x - size / 2, y - size / 2, size, size);
    break;
  case 1: // Square
    g.setColour(outline);
    g.fillRect(x - size / 2 - 1, y - size / 2 - 1, size + 2, size + 2);
    g.setColour(fill);
    g.fillRect(x - size / 2, y - size / 2, size, size);
    // Line inside: vertical for horizontal sliders, horizontal for vertical
    // sliders
    g.setColour(outline.darker(0.3f));
    if (isHorizontalSlider)
      g.drawLine(x, y - size * 0.25f, x, y + size * 0.25f,
                 1.5f); // Vertical line
    else
      g.drawLine(x - size * 0.25f, y, x + size * 0.25f, y,
                 1.5f); // Horizontal line
    break;
  case 2: // Rectangle (horizontal bar)
    g.setColour(outline);
    g.fillRoundedRectangle(x - size, y - size / 3 - 1, size * 2,
                           size * 0.66f + 2, 3.0f);
    g.setColour(fill);
    g.fillRoundedRectangle(x - size + 1, y - size / 3, size * 2 - 2,
                           size * 0.66f, 2.0f);
    // Line inside: vertical for horizontal sliders, horizontal for vertical
    // sliders
    g.setColour(outline.darker(0.3f));
    if (isHorizontalSlider)
      g.drawLine(x, y - size * 0.2f, x, y + size * 0.2f, 1.5f); // Vertical line
    else
      g.drawLine(x - size * 0.4f, y, x + size * 0.4f, y,
                 1.5f); // Horizontal line
    break;
  }
}

void DraggableControl::drawLabel(juce::Graphics &g,
                                 juce::Rectangle<float> bounds) {
  if (bounds.isEmpty() || bounds.getWidth() < 5 || bounds.getHeight() < 5)
    return;

  juce::Colour labelCol = controlData.textColour.getAlpha() > 0
                              ? controlData.textColour
                              : juce::Colours::white;
  g.setColour(labelCol);
  float labelFontSize =
      juce::jmax(8.0f, juce::jmin(controlData.fontSize, 24.0f));
  g.setFont(juce::FontOptions(labelFontSize).withStyle("Bold"));
  juce::String labelText = controlData.labelText;
  if (labelText.isNotEmpty())
    g.drawText(labelText, bounds.toNearestInt(), juce::Justification::centred,
               false);
}

void DraggableControl::drawPresetMenu(juce::Graphics &g,
                                      juce::Rectangle<float> bounds) {
  if (bounds.isEmpty() || bounds.getWidth() < 20 || bounds.getHeight() < 10)
    return;

  // Use control colors
  juce::Colour outer = controlData.knobOuterColour;
  juce::Colour inner = controlData.knobInnerColour;
  juce::Colour accent = controlData.knobIndicatorColour;
  juce::Colour textCol = controlData.textColour.getAlpha() > 0
                             ? controlData.textColour
                             : juce::Colours::white;

  if (controlData.presetExpanded) {
    // EXPANDED VIEW - shows dropdown with favorites and random
    // Header height should match the collapsed view height
    float headerH = controlData.bounds.getHeight() > 0
                        ? (float)controlData.bounds.getHeight()
                        : 30.0f;
    if (headerH > 40.0f)
      headerH = 30.0f; // Cap it if control was resized while expanded
    float itemH = 24.0f;

    // Background for entire dropdown (below the header)
    g.setColour(outer);
    g.fillRoundedRectangle(bounds.getX(), bounds.getY() + headerH,
                           bounds.getWidth(), bounds.getHeight() - headerH,
                           6.0f);

    // Header bar - same size as collapsed view
    auto headerBounds = juce::Rectangle<float>(bounds.getX(), bounds.getY(),
                                               bounds.getWidth(), headerH);
    g.setColour(inner.brighter(0.1f));
    g.fillRoundedRectangle(headerBounds, 6.0f);

    // Current preset name in header
    g.setColour(textCol);
    g.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
    juce::String presetText =
        controlData.labelText.isEmpty() ? "Preset 1" : controlData.labelText;
    g.drawText(presetText, headerBounds.reduced(30, 0).toNearestInt(),
               juce::Justification::centred, false);

    // Left/right arrows in header
    float arrowSize = headerH * 0.25f;
    float arrowY = headerBounds.getCentreY();
    g.setColour(accent);

    // Left arrow
    juce::Path leftArrow;
    float leftX = headerBounds.getX() + 12;
    leftArrow.addTriangle(leftX, arrowY, leftX + arrowSize,
                          arrowY - arrowSize * 0.6f, leftX + arrowSize,
                          arrowY + arrowSize * 0.6f);
    g.fillPath(leftArrow);

    // Right arrow
    float rightX = headerBounds.getRight() - 12;
    juce::Path rightArrow;
    rightArrow.addTriangle(rightX, arrowY, rightX - arrowSize,
                           arrowY - arrowSize * 0.6f, rightX - arrowSize,
                           arrowY + arrowSize * 0.6f);
    g.fillPath(rightArrow);

    // Dropdown items
    float y = headerBounds.getBottom() + 2;
    g.setFont(juce::FontOptions(11.0f));

    // Favorites tab
    g.setColour(accent.withAlpha(0.3f));
    g.fillRect(bounds.getX() + 4, y, bounds.getWidth() - 8, itemH);
    g.setColour(accent);
    g.drawText("Favorites",
               juce::Rectangle<float>(bounds.getX() + 10, y,
                                      bounds.getWidth() - 20, itemH)
                   .toNearestInt(),
               juce::Justification::centredLeft, false);
    y += itemH + 2;

    // Sample presets
    g.setColour(textCol.withAlpha(0.7f));
    g.drawText("  Init",
               juce::Rectangle<float>(bounds.getX() + 10, y,
                                      bounds.getWidth() - 20, itemH)
                   .toNearestInt(),
               juce::Justification::centredLeft, false);
    y += itemH;
    g.drawText("  Clean",
               juce::Rectangle<float>(bounds.getX() + 10, y,
                                      bounds.getWidth() - 20, itemH)
                   .toNearestInt(),
               juce::Justification::centredLeft, false);
    y += itemH;
    g.drawText("  Warm",
               juce::Rectangle<float>(bounds.getX() + 10, y,
                                      bounds.getWidth() - 20, itemH)
                   .toNearestInt(),
               juce::Justification::centredLeft, false);
    y += itemH;

    // Random button
    if (controlData.presetShowRandom) {
      y += 4;
      g.setColour(accent.withAlpha(0.5f));
      g.fillRoundedRectangle(bounds.getX() + 10, y, bounds.getWidth() - 20,
                             itemH, 4.0f);
      g.setColour(textCol);
      g.drawText("Random",
                 juce::Rectangle<float>(bounds.getX() + 10, y,
                                        bounds.getWidth() - 20, itemH)
                     .toNearestInt(),
                 juce::Justification::centred, false);
    }
  } else {
    // COLLAPSED VIEW - simple bar (Arturia style)
    // Background
    g.setColour(outer);
    g.fillRoundedRectangle(bounds, 4.0f);

    // Inner area
    auto innerBounds = bounds.reduced(2.0f);
    g.setColour(inner);
    g.fillRoundedRectangle(innerBounds, 3.0f);

    float arrowSize = bounds.getHeight() * 0.25f;
    float arrowY = bounds.getCentreY();

    // Left arrow (prev preset)
    float leftArrowX = bounds.getX() + 14;
    g.setColour(accent);
    juce::Path leftArrow;
    leftArrow.addTriangle(leftArrowX, arrowY, leftArrowX + arrowSize,
                          arrowY - arrowSize * 0.7f, leftArrowX + arrowSize,
                          arrowY + arrowSize * 0.7f);
    g.fillPath(leftArrow);

    // Right arrow (next preset)
    float rightArrowX = bounds.getRight() - 14;
    juce::Path rightArrow;
    rightArrow.addTriangle(rightArrowX, arrowY, rightArrowX - arrowSize,
                           arrowY - arrowSize * 0.7f, rightArrowX - arrowSize,
                           arrowY + arrowSize * 0.7f);
    g.fillPath(rightArrow);

    // Heart icon (favorite toggle) - bigger, rounder heart
    float heartX = bounds.getX() + 38;
    float heartY = arrowY;
    float hs = bounds.getHeight() * 0.5f; // bigger heart size

    juce::Path heart;
    // Rounder heart shape
    heart.startNewSubPath(heartX, heartY + hs * 0.4f);
    heart.cubicTo(heartX - hs * 0.6f, heartY, heartX - hs * 0.6f,
                  heartY - hs * 0.4f, heartX, heartY - hs * 0.15f);
    heart.cubicTo(heartX + hs * 0.6f, heartY - hs * 0.4f, heartX + hs * 0.6f,
                  heartY, heartX, heartY + hs * 0.4f);
    heart.closeSubPath();

    // Fill if favorite is on (presetShowFavorites used as toggle state)
    if (controlData.presetShowFavorites) {
      g.setColour(juce::Colour(0xffff6b6b)); // Pink/red heart when favorited
      g.fillPath(heart);
    } else {
      g.setColour(accent);
      g.strokePath(heart, juce::PathStrokeType(2.0f));
    }

    // Save icon (floppy disk style) - right side before arrow
    float saveX = bounds.getRight() - 38;
    float saveSize = bounds.getHeight() * 0.35f;
    g.setColour(accent);
    g.drawRoundedRectangle(saveX - saveSize / 2, arrowY - saveSize / 2,
                           saveSize, saveSize, 2.0f, 1.5f);
    g.fillRect(saveX - saveSize * 0.3f, arrowY - saveSize / 2, saveSize * 0.6f,
               saveSize * 0.25f);

    // Preset name text
    g.setColour(textCol);
    float fontSize = juce::jmax(10.0f, juce::jmin(controlData.fontSize, 14.0f));
    g.setFont(juce::FontOptions(fontSize));
    juce::String presetText =
        controlData.labelText.isEmpty() ? "Preset 1" : controlData.labelText;
    auto textBounds =
        juce::Rectangle<float>(bounds.getX() + 55, bounds.getY(),
                               bounds.getWidth() - 110, bounds.getHeight());
    g.drawText(presetText, textBounds.toNearestInt(),
               juce::Justification::centred, false);

    // Resize handle indicator (bottom-right corner)
    if (selected) {
      g.setColour(accent.withAlpha(0.5f));
      float handleSize = 6.0f;
      g.fillRect(bounds.getRight() - handleSize - 2,
                 bounds.getBottom() - handleSize - 2, handleSize, handleSize);
    }
  }
}

void DraggableControl::resized() { controlData.bounds = getBounds(); }

void DraggableControl::mouseDown(const juce::MouseEvent &e) {
  auto pos = e.getPosition();

  // Live parameter interaction handles for clicking
  if (!editMode) {
    if (controlData.type == ControlType::ToggleButton ||
        controlData.type == ControlType::TextButton) {
      controlData.liveValue = (controlData.liveValue > 0.5f) ? 0.0f : 1.0f;
      repaint();

      // Trigger the callback for audio preview for button clicks
      if (onLiveValueChanged)
        onLiveValueChanged(this, controlData.liveValue);

      // NOTE: do NOT call onMoved here — that repositions the control
    } else {
      dragStartValue = controlData.liveValue;
      dragStartY = e.getPosition().y;
      dragStartX = e.getPosition().x;
    }
    return;
  }

  // Check for preset menu interactive elements FIRST (before resize/drag)
  if (controlData.type == ControlType::PresetMenu) {
    auto bounds = getLocalBounds().toFloat().reduced(4);
    float arrowSize = bounds.getHeight() * 0.25f;
    float arrowY = bounds.getCentreY();

    // Left arrow click zone (previous preset)
    float leftArrowX = bounds.getX() + 14;
    juce::Rectangle<float> leftArrowZone(leftArrowX - 10, arrowY - 10, 20, 20);
    if (leftArrowZone.contains(pos.toFloat())) {
      if (onPresetPrevious)
        onPresetPrevious();
      return; // Don't drag
    }

    // Right arrow click zone (next preset)
    float rightArrowX = bounds.getRight() - 14;
    juce::Rectangle<float> rightArrowZone(rightArrowX - 10, arrowY - 10, 20,
                                          20);
    if (rightArrowZone.contains(pos.toFloat())) {
      if (onPresetNext)
        onPresetNext();
      return; // Don't drag
    }

    // Heart icon click zone (toggle favorite)
    float heartX = bounds.getX() + 38;
    juce::Rectangle<float> heartZone(heartX - 10, arrowY - 10, 20, 20);
    if (heartZone.contains(pos.toFloat())) {
      if (onPresetToggleFavorite)
        onPresetToggleFavorite();
      return; // Don't drag
    }

    // Save icon click zone
    float saveX = bounds.getRight() - 38;
    juce::Rectangle<float> saveZone(saveX - 10, arrowY - 10, 20, 20);
    if (saveZone.contains(pos.toFloat())) {
      if (onPresetSave)
        onPresetSave();
      return; // Don't drag
    }

    // Check if clicking on resize edge (for preset menu)
    if (selected) {
      int edgeZone = 8;
      bool onRight = pos.x > getWidth() - edgeZone;
      bool onBottom = pos.y > getHeight() - edgeZone;

      if (onRight && onBottom) {
        resizing = true;
        resizeEdge = ResizeEdge::BottomRight;
        resizeStart = e.getPosition();
        originalBounds = getBounds();
        return;
      } else if (onRight) {
        resizing = true;
        resizeEdge = ResizeEdge::Right;
        resizeStart = e.getPosition();
        originalBounds = getBounds();
        return;
      } else if (onBottom) {
        resizing = true;
        resizeEdge = ResizeEdge::Bottom;
        resizeStart = e.getPosition();
        originalBounds = getBounds();
        return;
      }
    }
  }

  dragging = true;
  dragOffset = e.getPosition();

  if (onSelected)
    onSelected(this);
}

void DraggableControl::mouseDrag(const juce::MouseEvent &e) {
  if (!editMode) {
    if (controlData.type == ControlType::ToggleButton ||
        controlData.type == ControlType::TextButton) {
      // Toggle button handled in mouseDown
      return;
    }

    float deltaY = (dragStartY - e.getPosition().y) / 200.0f;

    if (controlData.type == ControlType::HorizontalSlider) {
      float deltaX = (e.getPosition().x - dragStartX) / 200.0f;
      controlData.liveValue = juce::jlimit(0.0f, 1.0f, dragStartValue + deltaX);
    } else {
      controlData.liveValue = juce::jlimit(0.0f, 1.0f, dragStartValue + deltaY);
    }

    repaint();

    // Trigger the callback for audio preview
    if (onLiveValueChanged) {
      std::cout << "DraggableControl: " << controlData.id.toStdString()
                << " live value changed: " << controlData.liveValue
                << std::endl;
      onLiveValueChanged(this, controlData.liveValue);
    }

    return;
  }

  if (resizing) {
    auto delta = e.getPosition() - resizeStart;
    int newW = originalBounds.getWidth();
    int newH = originalBounds.getHeight();

    if (resizeEdge == ResizeEdge::Right ||
        resizeEdge == ResizeEdge::BottomRight) {
      newW = juce::jmax(100, originalBounds.getWidth() + delta.x);
    }
    if (resizeEdge == ResizeEdge::Bottom ||
        resizeEdge == ResizeEdge::BottomRight) {
      newH = juce::jmax(30, originalBounds.getHeight() + delta.y);
    }

    setSize(newW, newH);
    controlData.bounds.setSize(newW, newH);
    repaint();
    return;
  }

  if (dragging) {
    auto newPos = getPosition() + e.getPosition() - dragOffset;

    // Smart snap: snap to nearby controls (alignment guides)
    if (auto *parent = getParentComponent()) {
      const int snapThreshold = 8; // Pixels to snap within

      for (int i = 0; i < parent->getNumChildComponents(); ++i) {
        auto *sibling =
            dynamic_cast<DraggableControl *>(parent->getChildComponent(i));
        if (sibling && sibling != this) {
          auto sibBounds = sibling->getBounds();

          // Snap to left edge alignment
          if (std::abs(newPos.x - sibBounds.getX()) < snapThreshold)
            newPos.x = sibBounds.getX();

          // Snap to right edge alignment
          if (std::abs(newPos.x + getWidth() - sibBounds.getRight()) <
              snapThreshold)
            newPos.x = sibBounds.getRight() - getWidth();

          // Snap to top edge alignment (same row)
          if (std::abs(newPos.y - sibBounds.getY()) < snapThreshold)
            newPos.y = sibBounds.getY();

          // Snap to bottom edge alignment
          if (std::abs(newPos.y + getHeight() - sibBounds.getBottom()) <
              snapThreshold)
            newPos.y = sibBounds.getBottom() - getHeight();

          // Snap to center X alignment
          int myCenter = newPos.x + getWidth() / 2;
          int sibCenter = sibBounds.getCentreX();
          if (std::abs(myCenter - sibCenter) < snapThreshold)
            newPos.x = sibCenter - getWidth() / 2;

          // Snap to center Y alignment
          int myCenterY = newPos.y + getHeight() / 2;
          int sibCenterY = sibBounds.getCentreY();
          if (std::abs(myCenterY - sibCenterY) < snapThreshold)
            newPos.y = sibCenterY - getHeight() / 2;
        }
      }
    }

    // Also snap to grid if enabled
    if (snapEnabled && gridSize > 0) {
      newPos.x = (newPos.x / gridSize) * gridSize;
      newPos.y = (newPos.y / gridSize) * gridSize;
    }

    setTopLeftPosition(newPos);
    controlData.bounds = getBounds();

    if (onMoved)
      onMoved(this);
  }
}

void DraggableControl::mouseUp(const juce::MouseEvent &) {
  dragging = false;
  resizing = false;
  resizeEdge = ResizeEdge::None;
}

void DraggableControl::setSelected(bool sel) {
  selected = sel;
  repaint();
}
