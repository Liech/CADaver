#pragma once

#include "CADacomb/Core/Util/GUID.h"

#include <string>
#include <vector>

class GatedDatabase;
class ProjectReadView;
class ProjectSnapshot;

// Combo box component for selecting an asset from the project, optionally filtered by one or more types.
class AssetComboBox
{
  public:
    AssetComboBox();
    explicit AssetComboBox(const std::string& filterTypeInput);
    explicit AssetComboBox(std::vector<std::string> filterTypesInput);
    virtual ~AssetComboBox();

    bool render(GatedDatabase& gatedDatabase);
    bool render(const ProjectSnapshot& snapshot);
    bool render(const ProjectReadView& readView);

    const CADacomb::GUID& getSelectedGuid() const;
    void                  setSelectedGuid(const CADacomb::GUID& guid);

    const std::string& getFilterType() const;
    void               setFilterType(const std::string& filterTypeInput);

  private:
    bool matchesFilter(const std::string& itemType) const;
    bool renderItems(const std::vector<std::pair<CADacomb::GUID, std::string>>& matchingAssets);

    CADacomb::GUID           selectedGuid;
    std::string              filterType;
    std::vector<std::string> filterTypes;
};
