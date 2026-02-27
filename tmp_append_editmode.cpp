void CanvasComponent::setEditMode(bool edit) {
  editMode = edit;
  for (auto &ctrl : controlComponents) {
    if (ctrl)
      ctrl->setEditMode(edit);
  }
  repaint();
}
