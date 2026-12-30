#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "CADaverClient/Workspace/SelectionMode.h"
#include "Polyglot/Node.h"
#include "Workspace/Selection/SelectionEntry.h"

#include <map>
#include <nlohmann/json.hpp>
#include <utility>
#include <vector>

// Headless selection storage managing selected asset or subasset entries and subobject details.
class Selection final
{
  public:
    Selection();
    virtual ~Selection();

    void select(const SelectionEntry& entry);
    void addSelection(const SelectionEntry& entry);
    void removeSelection(const SelectionEntry& entry);
    void apply(const SelectionEntry& entry, SelectionMode mode);
    void apply(const std::vector<SelectionEntry>& newEntries, SelectionMode mode);
    void deselect(const CADacomb::GUID& targetGuid);
    void deselect(const CADacomb::GUID& targetGuid, const CADacomb::GUID& contextRegionGuid);
    void clear();

    bool                        isSelected(const CADacomb::GUID& targetGuid) const;
    bool                        isSelected(const CADacomb::GUID& targetGuid, const CADacomb::GUID& contextRegionGuid) const;
    const SelectionEntry*       findEntry(const CADacomb::GUID& targetGuid) const;
    const SelectionEntry*       findEntry(const CADacomb::GUID& targetGuid, const CADacomb::GUID& contextRegionGuid) const;
    std::vector<SelectionEntry> getEntries() const;
    size_t                      getRevision() const;

    nlohmann::json toJson() const;
    void           fromJson(const nlohmann::json& jsonObject);
    Polyglot::Node toAPI() const;

  private:
    std::map<std::pair<CADacomb::GUID, CADacomb::GUID>, SelectionEntry> entries;
    size_t                                                              revision = 0;
};
