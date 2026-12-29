#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Math/Interpolation/Gradient.h"
#include "Windows/Window.h"

#include <cstddef>
#include <limits>
#include <string>

// Interactive window for creating, inspecting, and editing GradientAsset scalar curves.
class GradientEditWindow final : public Window
{
  public:
    GradientEditWindow();
    virtual ~GradientEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void syncFromDatabase();
    void commitGradient();
    void createDefaultGradient();
    void fitViewRange();
    void renderCurveCanvas();
    void renderControls();
    void applyPreset(int presetIndex);
    void replaceStop(size_t index, double newPosition, double newValue);

    CADacomb::GUID                    currentAssetGuid;
    CADacomb::Interpolation::Gradient cachedGradient;
    std::string                       cachedName;
    size_t                            cachedRevision    = std::numeric_limits<size_t>::max();
    int                               selectedStopIndex = 0;
    int                               draggingStopIndex = -1;
    double                            viewMinY          = 0.0;
    double                            viewMaxY          = 1.0;
    bool                              autoApply         = true;
    bool                              hasUnsavedChanges = false;
    bool                              needsSync         = true;
};
