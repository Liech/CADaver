#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <string>

// Dialog window for configuring a JointBreakResource (enabled, maxForce, maxTorque).
class JointBreakEditWindow final : public Window
{
  public:
    JointBreakEditWindow();
    virtual ~JointBreakEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void dispatchUpdate();

    CADacomb::GUID currentGuid;
    bool           cachedEnabled   = true;
    float          cachedMaxForce  = 500.0f;
    float          cachedMaxTorque = 100.0f;
    bool           needsSync       = true;
};
