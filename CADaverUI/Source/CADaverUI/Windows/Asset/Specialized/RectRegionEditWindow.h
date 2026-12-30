#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <cstddef>
#include <glm/glm.hpp>
#include <limits>
#include <string>

// Interactive window for creating and editing RectRegionAsset local 2D min/max bounds.
class RectRegionEditWindow final : public Window
{
  public:
    RectRegionEditWindow();
    virtual ~RectRegionEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void syncFromDatabase();
    void commitBounds();
    void createDefaultRectRegion();

    CADacomb::GUID currentAssetGuid;
    std::string    cachedName;
    glm::vec2      cachedMin         = glm::vec2(-1.0f, -1.0f);
    glm::vec2      cachedMax         = glm::vec2(1.0f, 1.0f);
    size_t         cachedRevision    = std::numeric_limits<size_t>::max();
    bool           autoApply         = true;
    bool           hasUnsavedChanges = false;
    bool           needsSync         = true;
};
