#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <string>

// Window for configuring a SoftBodyResource in the project.
class SoftBodyEditWindow final : public Window
{
  public:
    SoftBodyEditWindow();
    virtual ~SoftBodyEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetBodyGuid);

  private:
    void dispatchUpdate();

    CADacomb::GUID currentBodyGuid;
    std::string    cachedMode               = "Volumetric";
    float          cachedMass               = 1.0f;
    float          cachedPressure           = 2000.0f;
    float          cachedEdgeCompliance     = 0.0001f;
    float          cachedBendCompliance     = 0.001f;
    float          cachedVolumeCompliance   = 0.0002f;
    int            cachedInternalResolution = 5;
    float          cachedDamping            = 0.25f;
    float          cachedFriction           = 0.4f;
    float          cachedRestitution        = 0.0f;
    int            cachedSolverIterations   = 12;
    bool           needsSync                = true;
};
