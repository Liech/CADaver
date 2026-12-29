#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <string>

// Lightweight cached asset metadata exposed while an asset is locked exclusively by an async worker.
class LockedAssetMetadata final
{
  public:
    LockedAssetMetadata();
    LockedAssetMetadata(const CADacomb::GUID& id, const std::string& name, const std::string& type, bool visible, float progress = 0.0f);
    virtual ~LockedAssetMetadata();

    const CADacomb::GUID& getId() const;
    void                  setId(const CADacomb::GUID& newId);

    const std::string& getName() const;
    void               setName(const std::string& newName);

    const std::string& getType() const;
    void               setType(const std::string& newType);

    bool isVisible() const;
    void setVisible(bool newVisible);

    float getProgress() const;
    void  setProgress(float newProgress);

  private:
    CADacomb::GUID id;
    std::string    name;
    std::string    type;
    bool           visible  = true;
    float          progress = 0.0f;
};
