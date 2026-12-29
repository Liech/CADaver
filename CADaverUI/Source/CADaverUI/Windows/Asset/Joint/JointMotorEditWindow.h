#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <string>

// Dialog window for configuring a JointMotorResource (axis, mode, target, PD gains, max force).
class JointMotorEditWindow final : public Window
{
  public:
    JointMotorEditWindow();
    virtual ~JointMotorEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void dispatchUpdate();

    CADacomb::GUID currentGuid;
    std::string    cachedAxis           = "AngularZ";
    std::string    cachedMode           = "Position";
    float          cachedTargetPosition = 0.0f;
    float          cachedTargetVelocity = 0.0f;
    float          cachedStiffness      = 100.0f;
    float          cachedDamping        = 10.0f;
    float          cachedMaxForce       = 1000.0f;
    bool           needsSync            = true;
};
