#include "UIElement/Menu/Create/MaterialMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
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
    CADacomb::GUID newGuid = CADacomb::GUID::random();
    windows.enqueue({
      {      "type",                                   "CreateMaterial" },
      {   "version",                                                  1 },
      { "assetGuid",                                 newGuid.toString() },
      {      "name",                                         "Material" },
      {     "color", std::vector<Polyglot::Node>{ 0.75f, 0.78f, 0.82f } },
      {     "index",                                                  1 }
    });

    windows.open("MaterialEdit");
    auto editWindow = std::dynamic_pointer_cast<MaterialEditWindow>(windows.get("MaterialEdit"));
    if (editWindow)
    {
        editWindow->setTarget(newGuid);
    }
}

#ifdef ISTESTPROJECT
#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/UndoStack.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("MaterialMenuEntry/TypeAndClick")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);
    windows.setCommandQueue(client.getCommandQueue());
    MaterialMenuEntry entry(client.getGatedDatabase(), client.getUndoStack(), windows);

    REQUIRE(entry.getType() == "Material");
    REQUIRE(entry.getLabel() == "Material");
    REQUIRE(entry.getPath() == "Create/Material");

    entry.click();
    REQUIRE(windows.getOpen().count("MaterialEdit") == 1);

    client.getCommandQueue().process(client.getSequencer());
    std::unique_ptr<ProjectReadView> view = client.getGatedDatabase().getReadView();
    REQUIRE(view->getProject().getAssetCount() == 1u);
}
#endif
