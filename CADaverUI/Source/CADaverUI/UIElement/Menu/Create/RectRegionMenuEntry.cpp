#include "UIElement/Menu/Create/RectRegionMenuEntry.h"

#include "CADacomb/Core/Util/GUID.h"
#include "Core/Database/Project.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/Asset/Specialized/RectRegionEditWindow.h"
#include "Windows/Windows.h"

#include <vector>

RectRegionMenuEntry::RectRegionMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Rect Region", "Create/Rect Region", "", gatedDatabase, undoStack, windows)
{
}

RectRegionMenuEntry::~RectRegionMenuEntry() {}

std::string RectRegionMenuEntry::getType() const
{
    return "RectRegion";
}

std::string RectRegionMenuEntry::getDescription() const
{
    return "Menu: Create/Rect Region\nCreates a new orientable RectRegionAsset in the project and opens the Rect Region Editor.";
}

void RectRegionMenuEntry::click()
{
    CADacomb::GUID newGuid = CADacomb::GUID::random();
    windows.enqueue({
      {      "type",                        "CreateRectRegion" },
      {   "version",                                         1 },
      { "assetGuid",                        newGuid.toString() },
      {      "name",                              "RectRegion" },
      {       "min", std::vector<Polyglot::Node>{ -1.0, -1.0 } },
      {       "max",   std::vector<Polyglot::Node>{ 1.0, 1.0 } }
    });

    windows.open("RectRegionEdit");
    auto editWindow = std::dynamic_pointer_cast<RectRegionEditWindow>(windows.get("RectRegionEdit"));
    if (editWindow)
    {
        editWindow->setTarget(newGuid);
    }
}

#ifdef ISTESTPROJECT
#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/UndoStack.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("RectRegionMenuEntry/TypeAndClick")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);
    windows.setCommandQueue(client.getCommandQueue());
    RectRegionMenuEntry entry(client.getGatedDatabase(), client.getUndoStack(), windows);

    REQUIRE(entry.getType() == "RectRegion");
    REQUIRE(entry.getLabel() == "Rect Region");
    REQUIRE(entry.getPath() == "Create/Rect Region");

    entry.click();
    REQUIRE(windows.getOpen().count("RectRegionEdit") == 1);

    client.getCommandQueue().process(client.getSequencer());
    std::unique_ptr<ProjectReadView> view = client.getGatedDatabase().getReadView();
    REQUIRE(view->getProject().getAssetCount() == 1u);
}
#endif
