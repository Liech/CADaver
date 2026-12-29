#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <cstddef>
#include <limits>
#include <string>

// Interactive window for creating and editing ConstantNumberAsset scalar values.
class ConstantNumberEditWindow final : public Window
{
  public:
    ConstantNumberEditWindow();
    virtual ~ConstantNumberEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void syncFromDatabase();
    void commitValue();
    void createDefaultNumber();

    CADacomb::GUID currentAssetGuid;
    std::string    cachedName;
    double         cachedValue       = 0.0;
    size_t         cachedRevision    = std::numeric_limits<size_t>::max();
    bool           autoApply         = true;
    bool           hasUnsavedChanges = false;
    bool           needsSync         = true;
};
