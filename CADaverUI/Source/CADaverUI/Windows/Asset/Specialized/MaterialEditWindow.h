#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <limits>
#include <string>

// Interactive window for creating and editing MaterialResource color and table index.
class MaterialEditWindow final : public Window
{
  public:
    MaterialEditWindow();
    virtual ~MaterialEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void syncFromDatabase();
    void commitMaterial();
    void createDefaultMaterial();

    CADacomb::GUID currentAssetGuid;
    std::string    cachedName;
    glm::vec3      cachedColor       = glm::vec3(0.75f, 0.78f, 0.82f);
    int            cachedIndex       = 1;
    size_t         cachedRevision    = std::numeric_limits<size_t>::max();
    bool           autoApply         = true;
    bool           hasUnsavedChanges = false;
    bool           needsSync         = true;
};
