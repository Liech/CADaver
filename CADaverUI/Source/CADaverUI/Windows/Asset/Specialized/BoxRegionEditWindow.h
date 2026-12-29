#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <cstddef>
#include <glm/glm.hpp>
#include <limits>
#include <string>

// Interactive window for creating and editing BoxRegionAsset local min/max bounds.
class BoxRegionEditWindow final : public Window
{
  public:
    BoxRegionEditWindow();
    virtual ~BoxRegionEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void syncFromDatabase();
    void commitBounds();
    void createDefaultBoxRegion();

    CADacomb::GUID currentAssetGuid;
    std::string    cachedName;
    glm::vec3      cachedMin         = glm::vec3(-1.0f, -1.0f, -1.0f);
    glm::vec3      cachedMax         = glm::vec3(1.0f, 1.0f, 1.0f);
    size_t         cachedRevision    = std::numeric_limits<size_t>::max();
    bool           autoApply         = true;
    bool           hasUnsavedChanges = false;
    bool           needsSync         = true;
};
