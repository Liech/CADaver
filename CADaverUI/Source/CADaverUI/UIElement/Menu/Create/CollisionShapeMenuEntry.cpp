#include "UIElement/Menu/Create/CollisionShapeMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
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
    CADacomb::GUID newGuid = CADacomb::GUID::random();
    windows.enqueue({
      {        "type", "CreateCollisionShape" },
      {     "version",                      1 },
      {   "assetGuid",     newGuid.toString() },
      {        "name",      "Collision Shape" },
      {    "friction",                    0.2 },
      { "restitution",                    0.0 }
    });

    windows.open("CollisionShapeEdit");
    auto editWindow = std::dynamic_pointer_cast<CollisionShapeEditWindow>(windows.get("CollisionShapeEdit"));
    if (editWindow)
    {
        editWindow->setTarget(newGuid);
    }
}

#ifdef ISTESTPROJECT
#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/UndoStack.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("CollisionShapeMenuEntry/TypeAndClick")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);
    windows.setCommandQueue(client.getCommandQueue());
    CollisionShapeMenuEntry entry(client.getGatedDatabase(), client.getUndoStack(), windows);

    REQUIRE(entry.getType() == "CollisionShape");
    REQUIRE(entry.getLabel() == "Collision Shape");
    REQUIRE(entry.getPath() == "Create/Collision Shape");

    entry.click();
    REQUIRE(windows.getOpen().count("CollisionShapeEdit") == 1);

    client.getCommandQueue().process(client.getSequencer());
    std::unique_ptr<ProjectReadView> view = client.getGatedDatabase().getReadView();
    REQUIRE(view->getProject().getAssetCount() == 1u);
}
#endif
