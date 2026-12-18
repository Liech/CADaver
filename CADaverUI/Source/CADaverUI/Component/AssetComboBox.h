#pragma once

#include "CADacomb/Util/GUID.h"

#include <string>
#include <vector>

class GatedDatabase;

// Combo box component for selecting an asset from the project, optionally filtered by one or more types.
class AssetComboBox
{
  public:
    AssetComboBox();
    explicit AssetComboBox(const std::string& filterTypeInput);
    explicit AssetComboBox(std::vector<std::string> filterTypesInput);
    virtual ~AssetComboBox();

    bool render(GatedDatabase& gatedDatabase);

    const CADacomb::GUID& getSelectedGuid() const;
    void                  setSelectedGuid(const CADacomb::GUID& guid);

    const std::string& getFilterType() const;
    void               setFilterType(const std::string& filterTypeInput);

  private:
    bool matchesFilter(const std::string& itemType) const;

    CADacomb::GUID           selectedGuid;
    std::string              filterType;
    std::vector<std::string> filterTypes;
};
