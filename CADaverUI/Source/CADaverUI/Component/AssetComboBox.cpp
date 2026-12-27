#include "Component/AssetComboBox.h"

#include "CADaverClient/Snapshot/ProjectSnapshot.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/LockedAssetMetadata.h"
#include "Core/Execution/ProjectReadView.h"

#include <imgui.h>
#include <utility>
#include <vector>

AssetComboBox::AssetComboBox()
  : selectedGuid("")
{
}

AssetComboBox::AssetComboBox(const std::string& filterTypeInput)
  : selectedGuid("")
  , filterType(filterTypeInput)
{
    if (!filterTypeInput.empty())
    {
        filterTypes.push_back(filterTypeInput);
    }
}

AssetComboBox::AssetComboBox(std::vector<std::string> filterTypesInput)
  : selectedGuid("")
  , filterTypes(std::move(filterTypesInput))
{
    if (!filterTypes.empty())
    {
        filterType = filterTypes.front();
    }
}

AssetComboBox::~AssetComboBox() {}

bool AssetComboBox::render(GatedDatabase& gatedDatabase)
{
    Polyglot::Node response = gatedDatabase.execute({
      {    "type", "GetAssets" },
      { "version",           1 }
    });

    std::vector<std::pair<CADacomb::GUID, std::string>> matchingAssets;
    if (response.contains("assets") && response["assets"].isArray())
    {
        for (const Polyglot::Node& item : response["assets"].asArray())
        {
            std::string itemType = item.contains("type") ? item["type"].asString() : "";
            if (matchesFilter(itemType))
            {
                std::string guidStr = item.contains("assetGuid") ? item["assetGuid"].asString() : "";
                std::string nameStr = item.contains("name") ? item["name"].asString() : "";
                matchingAssets.emplace_back(CADacomb::GUID(guidStr), nameStr);
            }
        }
    }

    return renderItems(matchingAssets);
}

bool AssetComboBox::render(const ProjectSnapshot& snapshot)
{
    std::vector<std::pair<CADacomb::GUID, std::string>> matchingAssets;
    for (const AssetSnapshot& asset : snapshot.getAssets())
    {
        if (matchesFilter(asset.getType()))
        {
            matchingAssets.emplace_back(asset.getId(), asset.getName());
        }
    }
    return renderItems(matchingAssets);
}

bool AssetComboBox::render(const ProjectReadView& readView)
{
    std::vector<std::pair<CADacomb::GUID, std::string>> matchingAssets;
    for (const std::shared_ptr<const Asset>& asset : readView.getProject().getAssets())
    {
        if (!asset)
        {
            continue;
        }
        const CADacomb::GUID& id = asset->getId();
        if (const LockedAssetMetadata* locked = readView.findLockedMetadata(id))
        {
            if (matchesFilter(locked->getType()))
            {
                matchingAssets.emplace_back(id, locked->getName());
            }
            continue;
        }
        if (matchesFilter(asset->getType()))
        {
            matchingAssets.emplace_back(id, asset->getName());
        }
    }
    return renderItems(matchingAssets);
}

bool AssetComboBox::renderItems(const std::vector<std::pair<CADacomb::GUID, std::string>>& matchingAssets)
{
    if (matchingAssets.empty())
    {
        selectedGuid = CADacomb::GUID();
        ImGui::BeginDisabled();
        if (ImGui::BeginCombo("Target Asset", "No matching assets"))
        {
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
        return false;
    }

    int currentIdx = -1;
    for (size_t i = 0; i < matchingAssets.size(); i++)
    {
        if (matchingAssets[i].first == selectedGuid)
        {
            currentIdx = static_cast<int>(i);
            break;
        }
    }

    if (currentIdx < 0)
    {
        currentIdx   = 0;
        selectedGuid = matchingAssets.front().first;
    }

    bool        changed      = false;
    std::string previewLabel = matchingAssets[static_cast<size_t>(currentIdx)].second;
    if (ImGui::BeginCombo("Target Asset", previewLabel.c_str()))
    {
        for (const auto& asset : matchingAssets)
        {
            bool        isSelected = (asset.first == selectedGuid);
            std::string itemLabel  = asset.second + "##" + asset.first.toString();
            if (ImGui::Selectable(itemLabel.c_str(), isSelected))
            {
                if (selectedGuid != asset.first)
                {
                    selectedGuid = asset.first;
                    changed      = true;
                }
            }
            if (isSelected)
            {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    return changed;
}

const CADacomb::GUID& AssetComboBox::getSelectedGuid() const
{
    return selectedGuid;
}

void AssetComboBox::setSelectedGuid(const CADacomb::GUID& guid)
{
    selectedGuid = guid;
}

const std::string& AssetComboBox::getFilterType() const
{
    return filterType;
}

void AssetComboBox::setFilterType(const std::string& filterTypeInput)
{
    filterType = filterTypeInput;
    filterTypes.clear();
    if (!filterTypeInput.empty())
    {
        filterTypes.push_back(filterTypeInput);
    }
}

bool AssetComboBox::matchesFilter(const std::string& itemType) const
{
    if (filterTypes.empty())
    {
        return true;
    }
    for (const std::string& allowed : filterTypes)
    {
        if (itemType == allowed)
        {
            return true;
        }
    }
    return false;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetComboBox/DefaultState")
{
    AssetComboBox combo("Cad");
    CHECK(combo.getFilterType() == "Cad");
    CHECK(combo.getSelectedGuid() == CADacomb::GUID());

    CADacomb::GUID target = CADacomb::GUID::random();
    combo.setSelectedGuid(target);
    CHECK(combo.getSelectedGuid() == target);
}
#endif
