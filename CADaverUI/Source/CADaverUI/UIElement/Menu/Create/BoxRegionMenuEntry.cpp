#include "UIElement/Menu/Create/BoxRegionMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/Specialized/BoxRegionEditWindow.h"
#include "Windows/Windows.h"

#include <nlohmann/json.hpp>
#include <vector>

BoxRegionMenuEntry::BoxRegionMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Box Region", "Create/Box Region", "", gatedDatabase, undoStack, windows)
{
}

BoxRegionMenuEntry::~BoxRegionMenuEntry() {}

std::string BoxRegionMenuEntry::getType() const
{
    return "BoxRegion";
}

std::string BoxRegionMenuEntry::getDescription() const
{
    return "Menu: Create/Box Region\nCreates a new orientable BoxRegionAsset in the project and opens the Box Region Editor.";
}

void BoxRegionMenuEntry::click()
{
    nlohmann::json res = gatedDatabase
                           .execute({
                             {      "type",                               "CreateBoxRegion" },
                             {   "version",                                               1 },
                             { "assetGuid",             CADacomb::GUID::random().toString() },
                             {      "name",                                     "BoxRegion" },
                             {       "min", std::vector<Polyglot::Node>{ -1.0, -1.0, -1.0 } },
                             {       "max",    std::vector<Polyglot::Node>{ 1.0, 1.0, 1.0 } }
    })
                           .toJson();

    windows.open("BoxRegionEdit");
    if (res.value("type", std::string()) == "CreateBoxRegion" && res.contains("asset"))
    {
        auto editWindow = std::dynamic_pointer_cast<BoxRegionEditWindow>(windows.get("BoxRegionEdit"));
        if (editWindow)
        {
            editWindow->setTarget(CADacomb::GUID(res.at("asset").get<std::string>()));
        }
    }
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("BoxRegionMenuEntry/TypeAndClick")
{
    GatedDatabase      db;
    UndoStack          us(db);
    Windows            windows;
    BoxRegionMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "BoxRegion");
    REQUIRE(entry.getLabel() == "Box Region");
    REQUIRE(entry.getPath() == "Create/Box Region");

    entry.click();
    REQUIRE(windows.getOpen().count("BoxRegionEdit") == 1);

    nlohmann::json countRes = db.execute({
                                           {    "type", "GetAssetCount" },
                                           { "version",               1 }
    })
                                .toJson();
    REQUIRE(countRes.at("count").get<size_t>() == 1);
}
#endif
