#pragma once
#include "ProjectData.h"
#include <JuceHeader.h>

class DraggableControl : public juce::Component {
public:
  DraggableControl(const ControlData &data);
  ~DraggableControl() override = default;

  void paint(juce::Graphics &g) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent &e) override;
  void mouseDrag(const juce::MouseEvent &e) override;
  void mouseUp(const juce::MouseEvent &e) override;

  ControlData &getData() { return controlData; }
  const ControlData &getData() const { return controlData; }

  void setSelected(bool selected);
  bool isSelected() const { return selected; }

  void setKnobImage(const juce::Image &img) {
    knobImage = img;
    repaint();
  }

  void setSnapToGrid(bool snap, int size = 10) {
    snapEnabled = snap;
    gridSize = size;
  }
  void setEditMode(bool edit) {
    editMode = edit;
    repaint();
  }
  bool isEditMode() const { return editMode; }

  std::function<void(DraggableControl *)> onSelected;
  std::function<void(DraggableControl *)> onMoved;
  std::function<void()> onPresetNext;           // Right arrow clicked
  std::function<void()> onPresetPrevious;       // Left arrow clicked
  std::function<void()> onPresetToggleFavorite; // Heart clicked
  std::function<void()> onPresetSave;           // Save icon clicked
  std::function<void(DraggableControl *, float)> onLiveValueChanged;

private:
  ControlData controlData; // Store by value, not reference
  bool selected = false;
  bool dragging = false;
  juce::Point<int> dragOffset;
  juce::Image knobImage;

  bool snapEnabled = false;
  int gridSize = 10;

  bool editMode = true;
  float dragStartValue = 0.5f;
  int dragStartY = 0;
  int dragStartX = 0;

  // Edge resizing
  bool resizing = false;
  enum class ResizeEdge { None, Right, Bottom, BottomRight };
  ResizeEdge resizeEdge = ResizeEdge::None;
  juce::Point<int> resizeStart;
  juce::Rectangle<int> originalBounds;

  void drawKnob(juce::Graphics &g, juce::Rectangle<float> bounds);
  void drawSlider(juce::Graphics &g, juce::Rectangle<float> bounds,
                  bool horizontal);
  void drawButton(juce::Graphics &g, juce::Rectangle<float> bounds,
                  bool toggle);
  void drawLabel(juce::Graphics &g, juce::Rectangle<float> bounds);
  void drawThumb(juce::Graphics &g, float x, float y, juce::Colour fill,
                 juce::Colour outline, int style,
                 bool isHorizontalSlider = true);
  void drawPresetMenu(juce::Graphics &g, juce::Rectangle<float> bounds);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DraggableControl)
};
