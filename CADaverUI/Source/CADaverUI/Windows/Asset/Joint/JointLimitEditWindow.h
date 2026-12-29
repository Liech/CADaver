#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <string>

// Dialog window for configuring a JointLimitResource (axis, hard limit, soft limit, friction).
class JointLimitEditWindow final : public Window
{
  public:
    JointLimitEditWindow();
    virtual ~JointLimitEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void dispatchUpdate();

    CADacomb::GUID currentGuid;
    std::string    cachedAxis          = "AngularZ";
    std::string    cachedHardMode      = "Limited";
    float          cachedHardMin       = -1.0f;
    float          cachedHardMax       = 1.0f;
    bool           cachedSoftEnabled   = false;
    float          cachedSoftMin       = -0.5f;
    float          cachedSoftMax       = 0.5f;
    float          cachedSoftStiffness = 20.0f;
    float          cachedSoftDamping   = 2.0f;
    float          cachedFriction      = 0.0f;
    bool           needsSync           = true;
};
