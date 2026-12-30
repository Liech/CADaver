#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <memory>
#include <nlohmann/json.hpp>
#include <vector>

class SubObjectSelection;

// Represents a selected asset or subasset GUID and all subobject selections within it.
class SelectionEntry final
{
  public:
    SelectionEntry();
    virtual ~SelectionEntry();

    const CADacomb::GUID&                                  getTargetGuid() const;
    void                                                   setTargetGuid(const CADacomb::GUID& guid);
    const CADacomb::GUID&                                  getContextRegionGuid() const;
    void                                                   setContextRegionGuid(const CADacomb::GUID& guid);
    bool                                                   hasContextRegion() const;
    std::vector<std::shared_ptr<const SubObjectSelection>> getSubObjects() const;
    bool                                                   hasSubObjects() const;
    void                                                   addSubObject(std::shared_ptr<SubObjectSelection> subObject);
    void                                                   removeSubObject(const std::string& type);
    void                                                   clearSubObjects();
    void                                                   merge(const SelectionEntry& other);
    void                                                   subtract(const SelectionEntry& other);

    nlohmann::json toJson() const;
    void           fromJson(const nlohmann::json& jsonObject);

  private:
    CADacomb::GUID                                   targetGuid;
    CADacomb::GUID                                   contextRegionGuid;
    std::vector<std::shared_ptr<SubObjectSelection>> subObjects;
};
