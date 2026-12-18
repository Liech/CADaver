#pragma once

#include "CADacomb/Geometry/CAD/Curve/CurveSplitMode.h"
#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <cstddef>
#include <limits>
#include <string>

// Interactive window for creating, inspecting, and editing SplitCurveAsset parameters.
class SplitCurveEditWindow : public Window
{
  public:
    SplitCurveEditWindow();
    virtual ~SplitCurveEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void syncFromDatabase();
    void commitSettings();
    void createDefaultSplitCurve();

    CADacomb::GUID                currentAssetGuid;
    std::string                   cachedName;
    std::string                   linkedCurveGuid;
    CADacomb::CAD::CurveSplitMode cachedMode        = CADacomb::CAD::CurveSplitMode::FixedCount;
    size_t                        cachedCount       = 8;
    double                        cachedDistance    = 1.0;
    size_t                        outputCurveCount  = 0;
    size_t                        cachedSignature   = std::numeric_limits<size_t>::max();
    bool                          autoApply         = true;
    bool                          hasUnsavedChanges = false;
    bool                          needsSync         = true;
};
