#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <string>

// Small window for configuring a RigidBodyAsset in the project.
class RigidBodyEditWindow final : public Window
{
  public:
    RigidBodyEditWindow();
    virtual ~RigidBodyEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetBodyGuid);

  private:
    CADacomb::GUID currentBodyGuid;
    bool           cachedStatic = false;
    bool           needsSync    = true;
};
