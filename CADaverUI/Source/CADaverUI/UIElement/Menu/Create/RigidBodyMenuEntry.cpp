#include "UIElement/Menu/Create/RigidBodyMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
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
    CADacomb::GUID newGuid = CADacomb::GUID::random();
    windows.enqueue({
      {      "type",  "CreateRigidBody" },
      {   "version",                  1 },
      { "assetGuid", newGuid.toString() },
      {      "name",        "RigidBody" },
      {  "isStatic",              false }
    });

    windows.open("RigidBodyEdit");
    auto editWindow = std::dynamic_pointer_cast<RigidBodyEditWindow>(windows.get("RigidBodyEdit"));
    if (editWindow)
    {
        editWindow->setTarget(newGuid);
    }
}

#ifdef ISTESTPROJECT
#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/UndoStack.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("RigidBodyMenuEntry/TypeAndClick")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);
    windows.setCommandQueue(client.getCommandQueue());
    RigidBodyMenuEntry entry(client.getGatedDatabase(), client.getUndoStack(), windows);

    REQUIRE(entry.getType() == "RigidBody");
    REQUIRE(entry.getLabel() == "Rigid Body");
    REQUIRE(entry.getPath() == "Create/Rigid Body");

    entry.click();
    REQUIRE(windows.getOpen().count("RigidBodyEdit") == 1);

    client.getCommandQueue().process(client.getSequencer());
    std::unique_ptr<ProjectReadView> view = client.getGatedDatabase().getReadView();
    REQUIRE(view->getProject().getAssetCount() == 1u);
}
#endif
