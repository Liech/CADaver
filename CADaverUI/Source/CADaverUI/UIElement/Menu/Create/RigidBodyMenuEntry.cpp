#include "UIElement/Menu/Create/RigidBodyMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/RigidBodyEditWindow.h"
#include "Windows/Windows.h"

#include <nlohmann/json.hpp>

RigidBodyMenuEntry::RigidBodyMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Rigid Body", "Create/Rigid Body", "", gatedDatabase, undoStack, windows)
{
}

RigidBodyMenuEntry::~RigidBodyMenuEntry() {}

std::string RigidBodyMenuEntry::getType() const
{
    return "RigidBody";
}

std::string RigidBodyMenuEntry::getDescription() const
{
    return "Menu: Create/Rigid Body\nCreates a new RigidBodyAsset SceneGraph node in the project and opens the RigidBody Editor.";
}

void RigidBodyMenuEntry::click()
{
    nlohmann::json res = gatedDatabase
                           .execute({
                             {      "type",                   "CreateRigidBody" },
                             {   "version",                                   1 },
                             { "assetGuid", CADacomb::GUID::random().toString() },
                             {      "name",                         "RigidBody" },
                             {  "isStatic",                               false }
    })
                           .toJson();

    windows.open("RigidBodyEdit");
    if (res.value("type", std::string()) == "CreateRigidBody" && res.contains("asset"))
    {
        auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
        if (editWindow)
        {
            editWindow->setTarget(CADacomb::GUID(res.at("asset").get<std::string>()));
        }
    }
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("RigidBodyMenuEntry/TypeAndClick")
{
    GatedDatabase      db;
    UndoStack          us(db);
    Windows            windows;
    RigidBodyMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "RigidBody");
    REQUIRE(entry.getLabel() == "Rigid Body");
    REQUIRE(entry.getPath() == "Create/Rigid Body");

    entry.click();
    REQUIRE(windows.getOpen().count("RigidBodyEdit") == 1);

    nlohmann::json countRes = db.execute({
                                           {    "type", "GetAssetCount" },
                                           { "version",               1 }
    })
                                .toJson();
    REQUIRE(countRes.at("count").get<size_t>() == 1);
}
#endif
