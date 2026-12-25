#include "Windows/App/About/AssetsInfoWindow.h"

#include "Core/Database/Asset.h"
#include "Core/Database/CadaverAssetFactory.h"

#include <algorithm>
#include <imgui.h>

AssetsInfoWindow::AssetsInfoWindow() {}

AssetsInfoWindow::~AssetsInfoWindow() {}

std::string AssetsInfoWindow::getType() const
{
    return "AssetsInfo";
}

std::string AssetsInfoWindow::getDescription() const
{
    return "Window: AssetsInfo\n"
           "Title: Assets\n"
           "Purpose: Interactive reference browser displaying all asset classes registered in CadaverAssetFactory along with their descriptions.\n\n"
           "Parameters:\n"
           "  - Left Pane (IndexPane): Alphabetically sorted list of registered asset types\n"
           "  - Right Pane (ContentPane): Full asset class description (purpose, ports and usage)\n\n"
           "Dispatched Command: None (read-only documentation window)";
}

void AssetsInfoWindow::selectAsset(const std::string& assetType)
{
    if (!loaded)
    {
        loadData();
    }

    for (size_t i = 0; i < entries.size(); i++)
    {
        if (entries[i].first == assetType)
        {
            selectedIndex     = static_cast<int>(i);
            scrollToSelection = true;
            break;
        }
    }
}

void AssetsInfoWindow::loadData()
{
    entries.clear();

    CadaverAssetFactory::registerAssets();
    CADacomb::Scene::AssetFactory& factory = CADacomb::Scene::AssetFactory::instance();
    for (const std::string& type : factory.getRegisteredTypes())
    {
        auto asset        = factory.create(type);
        auto cadaverAsset = dynamic_cast<const Asset*>(asset.get());
        if (cadaverAsset)
        {
            entries.push_back({ type, cadaverAsset->getDescription() });
        }
    }

    std::sort(entries.begin(), entries.end(), [](const std::pair<std::string, std::string>& a, const std::pair<std::string, std::string>& b) { return a.first < b.first; });

    if (selectedIndex >= static_cast<int>(entries.size()))
    {
        selectedIndex = 0;
    }

    loaded = true;
}

void AssetsInfoWindow::render()
{
    if (!openState)
    {
        return;
    }

    if (!loaded)
    {
        loadData();
    }

    ImGui::SetNextWindowSize(ImVec2(800.0f, 520.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Assets", &openState))
    {
        handleEscapeClose();
        ImGui::BeginChild("IndexPane", ImVec2(240.0f, 0.0f), true);
        for (size_t i = 0; i < entries.size(); i++)
        {
            bool isSelected = (selectedIndex == static_cast<int>(i));
            if (isSelected && scrollToSelection)
            {
                ImGui::SetScrollHereY(0.5f);
                scrollToSelection = false;
            }
            if (ImGui::Selectable(entries[i].first.c_str(), isSelected))
            {
                selectedIndex = static_cast<int>(i);
            }
        }
        ImGui::EndChild();

        ImGui::SameLine();

        ImGui::BeginChild("ContentPane", ImVec2(0.0f, 0.0f), true);
        if (selectedIndex >= 0 && selectedIndex < static_cast<int>(entries.size()))
        {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(entries[selectedIndex].second.c_str());
            ImGui::PopTextWrapPos();
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetsInfoWindow/ConstructionAndType")
{
    AssetsInfoWindow win;
    REQUIRE(win.getType() == "AssetsInfo");
    REQUIRE(!win.getDescription().empty());
    win.selectAsset("NonExistent");
    win.selectAsset("Curve");
}
#endif