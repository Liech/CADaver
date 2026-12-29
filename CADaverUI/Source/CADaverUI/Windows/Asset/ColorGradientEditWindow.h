#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADacomb/Math/Interpolation/ColorGradient.h"
#include "Windows/Window.h"

#include <cstddef>
#include <limits>
#include <string>

// Interactive window for creating, inspecting, and editing ColorGradientAsset color ramps.
class ColorGradientEditWindow final : public Window
{
  public:
    ColorGradientEditWindow();
    virtual ~ColorGradientEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void syncFromDatabase();
    void commitColorGradient();
    void createDefaultColorGradient();
    void renderGradientBar();
    void renderControls();
    void applyPreset(int presetIndex);
    void replaceStop(size_t index, double newPosition, const CADacomb::Interpolation::Color& newColor);

    CADacomb::GUID                         currentAssetGuid;
    CADacomb::Interpolation::ColorGradient cachedGradient;
    std::string                            cachedName;
    size_t                                 cachedRevision    = std::numeric_limits<size_t>::max();
    int                                    selectedStopIndex = 0;
    int                                    draggingStopIndex = -1;
    bool                                   autoApply         = true;
    bool                                   hasUnsavedChanges = false;
    bool                                   needsSync         = true;
};
