#pragma once

#include <QImage>
#include <QRectF>
#include <QUndoCommand>

class Model;
struct Camera;
class CameraGraphicsItem;

// Prototype camera backgrounds for rapid playtesting: a ticked empty camera
// (Camera::mGenerateBackground, toggled by the checkbox painted on the
// camera in the main scene) gets a
// background baked on export to .lvl, without the user having to import a
// CAM image by hand. The baked image is a screenshot-style render of the
// editor view of that camera: editor grid, map object rects and collision
// lines (in the editor's type colours) composited into a 640x240 image.
//
// The bake is ephemeral by design: callers run it on a throwaway copy of the
// model (from Exporter.cpp) whose JSON is fed to the .lvl exporter and then
// discarded. The saved .json therefore never contains a baked image - only
// the per-camera opt-in flag - and the baked camera exists solely in the
// exported .lvl. Unticked cameras are never baked, and cameras with a real
// imported image are never overwritten.
struct GeneratedBackgroundsResult final
{
    int mGeneratedCount = 0;
    // Ticked cameras that could not get a background because all 100 camera
    // ids (0-99) were already in use.
    int mSkippedNoFreeCamId = 0;
};

// Scene-space rect of `cam`'s visible area, i.e. the part of the editor view
// that ends up on screen (and therefore in the baked 640x240 image).
QRectF GeneratedCameraSourceRect(const Model& model, const Camera& cam);

// True if `cam` has been ticked for baking (Camera::mGenerateBackground) and
// has no real background image to preserve.
bool CameraNeedsGeneratedBackground(const Model& model, const Camera& cam);

// Renders the prototype background for a single camera at 640x240.
QImage RenderGeneratedCameraBackground(const Model& model, const Camera& cam);

// Bakes backgrounds into every ticked imageless camera, mutating the given
// model in place (name/id/image). Callers must use a throwaway model copy so
// the baked images never reach the saved .json.
GeneratedBackgroundsResult GenerateMissingCameraBackgrounds(Model& model);

// Undoable toggle of Camera::mGenerateBackground, used when the user clicks
// the checkbox painted on an empty camera in the main scene.
class SetGenerateBackgroundCommand final : public QUndoCommand
{
public:
    explicit SetGenerateBackgroundCommand(CameraGraphicsItem* pItem);

    void redo() override;
    void undo() override;

private:
    CameraGraphicsItem* mItem = nullptr;
    Camera* mCamera = nullptr;
    bool mOldValue = false;
    bool mNewValue = false;
};
