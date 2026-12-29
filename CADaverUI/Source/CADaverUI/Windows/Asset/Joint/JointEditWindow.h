#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <string>

// Dialog window for configuring a JointAsset (preset, swing type, enabled state).
class JointEditWindow final : public Window
{
  public:
    JointEditWindow();
    virtual ~JointEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void dispatchUpdate();

    CADacomb::GUID currentGuid;
    std::string    cachedPreset    = "Fixed";
    std::string    cachedSwingType = "Pyramid";
    bool           cachedEnabled   = true;
    bool           needsSync       = true;
};
