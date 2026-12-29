#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <cstddef>
#include <limits>
#include <string>

// Interactive window for creating and editing CollisionShapeResource friction and restitution.
class CollisionShapeEditWindow final : public Window
{
  public:
    CollisionShapeEditWindow();
    virtual ~CollisionShapeEditWindow();

    std::string getType() const override;
    std::string getDescription() const override;
    void        render() override;

    void setTarget(const CADacomb::GUID& targetGuid);

  private:
    void syncFromDatabase();
    void commitCollisionShape();
    void createDefaultCollisionShape();

    CADacomb::GUID currentAssetGuid;
    std::string    cachedName;
    float          cachedFriction    = 0.2f;
    float          cachedRestitution = 0.0f;
    size_t         cachedRevision    = std::numeric_limits<size_t>::max();
    bool           autoApply         = true;
    bool           hasUnsavedChanges = false;
    bool           needsSync         = true;
};
