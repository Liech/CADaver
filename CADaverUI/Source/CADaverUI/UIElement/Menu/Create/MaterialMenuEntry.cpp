#include "UIElement/Menu/Create/MaterialMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/Specialized/MaterialEditWindow.h"
#include "Windows/Windows.h"

#include <nlohmann/json.hpp>
#include <vector>

MaterialMenuEntry::MaterialMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Material", "Create/Material", "", gatedDatabase, undoStack, windows)
{
}

MaterialMenuEntry::~MaterialMenuEntry() {}

std::string MaterialMenuEntry::getType() const
{
    return "Material";
}

std::string MaterialMenuEntry::getDescription() const
{
    return "Menu: Create/Material\nCreates a new MaterialResource in the project and opens the Material Editor.";
}

void MaterialMenuEntry::click()
{
    nlohmann::json res = gatedDatabase
                           .execute({
                             {      "type",                                   "CreateMaterial" },
                             {   "version",                                                  1 },
                             { "assetGuid",                CADacomb::GUID::random().toString() },
                             {      "name",                                         "Material" },
                             {     "color", std::vector<Polyglot::Node>{ 0.75f, 0.78f, 0.82f } },
                             {     "index",                                                  1 }
    })
                           .toJson();

    windows.open("MaterialEdit");
    if (res.value("type", std::string()) == "CreateMaterial" && res.contains("asset"))
    {
        auto editWindow = std::dynamic_pointer_cast<MaterialEditWindow>(windows.get("MaterialEdit"));
        if (editWindow)
        {
            editWindow->setTarget(CADacomb::GUID(res.at("asset").get<std::string>()));
        }
    }
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("MaterialMenuEntry/TypeAndClick")
{
    GatedDatabase     db;
    UndoStack         us(db);
    Windows           windows;
    MaterialMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "Material");
    REQUIRE(entry.getLabel() == "Material");
    REQUIRE(entry.getPath() == "Create/Material");

    entry.click();
    REQUIRE(windows.getOpen().count("MaterialEdit") == 1);

    nlohmann::json countRes = db.execute({
                                           {    "type", "GetAssetCount" },
                                           { "version",               1 }
    })
                                .toJson();
    REQUIRE(countRes.at("count").get<size_t>() == 1);
}
#endif
