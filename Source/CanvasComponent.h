#pragma once
#include "DraggableControl.h"
#include "ProjectData.h"
#include <JuceHeader.h>

class CanvasComponent : public juce::Component {
public:
  CanvasComponent(ProjectData &project);
  ~CanvasComponent() override = default;

  void paint(juce::Graphics &g) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent &e) override;

  void setBackgroundImage(const juce::File &file);
  void addControl(ControlType type, juce::Point<int> position);
  void deleteSelectedControl();
  void clearSelection();
  void selectControl(DraggableControl *ctrl);

  DraggableControl *getSelectedControl() { return selectedControl; }
  DraggableControl *getControlAt(int index) {
    if (index >= 0 && (size_t)index < controlComponents.size())
      return controlComponents[(size_t)index].get();
    return nullptr;
  }
  int getNumControls() const { return (int)controlComponents.size(); }

  std::function<void(DraggableControl *)> onControlSelected;
  std::function<void(DraggableControl *, float)> onLiveValueChanged;

  // Grid snapping
  void setSnapToGrid(bool snap) { snapToGrid = snap; }
  bool getSnapToGrid() const { return snapToGrid; }
  void setGridSize(int size) { gridSize = size; }

  void refreshFromProject();
  void syncControlDataToProject(); // Sync control data from components back to
                                   // projectData
  ControlData removeLastControlAndGetData(); // Remove last control and return
                                             // its data with colors
  void addControlFromData(
      const ControlData &data); // Add control from existing data (for redo)
  void alignSelectedRow(); // Align all controls in same row as selected control
  void applyStyleToRow(
      int style); // Apply thumb/button style to all same-type controls in row
  void
  centerSelectedControl(); // Center selected control horizontally on canvas

  void setEditMode(bool edit);
  bool isEditMode() const { return editMode; }

private:
  bool editMode = true;
  ProjectData &projectData;
  juce::Image backgroundImage;
  std::vector<std::unique_ptr<DraggableControl>> controlComponents;
  DraggableControl *selectedControl = nullptr;

  void moveRowWithControl(DraggableControl *movedCtrl, juce::Point<int> delta);

  bool snapToGrid = false;
  int gridSize = 10;
  juce::Point<int> lastDragPosition;
  std::vector<DraggableControl *>
      rowMembers;    // Controls in the row at drag start
  int rowStartY = 0; // Y position of row at drag start

public:
  bool moveRowMode =
      true; // When true, move entire row; when false, move single control

  // Click position for manual placement
  juce::Point<int> lastClickPosition{-1,
                                     -1}; // Stores where user clicked on canvas
  std::function<void(ControlType, juce::Point<int>)> onPlaceControl;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CanvasComponent)
};
