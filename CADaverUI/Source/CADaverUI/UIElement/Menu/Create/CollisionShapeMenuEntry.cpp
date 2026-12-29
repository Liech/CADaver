#include "UIElement/Menu/Create/CollisionShapeMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Asset/Specialized/CollisionShapeEditWindow.h"
#include "Windows/Windows.h"

#include <nlohmann/json.hpp>

CollisionShapeMenuEntry::CollisionShapeMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Collision Shape", "Create/Collision Shape", "", gatedDatabase, undoStack, windows)
{
}

CollisionShapeMenuEntry::~CollisionShapeMenuEntry() {}

std::string CollisionShapeMenuEntry::getType() const
{
    return "CollisionShape";
}

std::string CollisionShapeMenuEntry::getDescription() const
{
    return "Menu: Create/Collision Shape\nCreates a new CollisionShapeResource in the project and opens the Collision Shape Editor.";
}

void CollisionShapeMenuEntry::click()
{
    nlohmann::json res =
      gatedDatabase
        .execute({
          {        "type",              "CreateCollisionShape" },
          {     "version",                                   1 },
          {   "assetGuid", CADacomb::GUID::random().toString() },
          {        "name",                   "Collision Shape" },
          {    "friction",                                 0.2 },
          { "restitution",                                 0.0 }
    })
        .toJson();

    windows.open("CollisionShapeEdit");
    if (res.value("type", std::string()) == "CreateCollisionShape" && res.contains("asset"))
    {
        auto editWindow = std::dynamic_pointer_cast<CollisionShapeEditWindow>(windows.get("CollisionShapeEdit"));
        if (editWindow)
        {
            editWindow->setTarget(CADacomb::GUID(res.at("asset").get<std::string>()));
        }
    }
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("CollisionShapeMenuEntry/TypeAndClick")
{
    GatedDatabase           db;
    UndoStack               us(db);
    Windows                 windows;
    CollisionShapeMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "CollisionShape");
    REQUIRE(entry.getLabel() == "Collision Shape");
    REQUIRE(entry.getPath() == "Create/Collision Shape");

    entry.click();
    REQUIRE(windows.getOpen().count("CollisionShapeEdit") == 1);

    nlohmann::json countRes = db.execute({
                                           {    "type", "GetAssetCount" },
                                           { "version",               1 }
    })
                                .toJson();
    REQUIRE(countRes.at("count").get<size_t>() == 1);
}
#endif
