#include "UIElement/Menu/Help/AssetsInfoMenuEntry.h"

#include "Windows/Windows.h"

AssetsInfoMenuEntry::AssetsInfoMenuEntry(GatedDatabase& gatedDatabase, UndoStack& undoStack, Windows& windows)
  : MenuEntry("Assets", "Help/Assets", "", gatedDatabase, undoStack, windows)
{
}

AssetsInfoMenuEntry::~AssetsInfoMenuEntry() {}

std::string AssetsInfoMenuEntry::getType() const
{
    return "Assets";
}

std::string AssetsInfoMenuEntry::getDescription() const
{
    return "Menu: Help/Assets\nOpens the reference of all registered asset classes and their descriptions.";
}

void AssetsInfoMenuEntry::click()
{
    windows.open("AssetsInfo");
}

#ifdef ISTESTPROJECT
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Execution/UndoStack.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetsInfoMenuEntry/TypeAndClick")
{
    GatedDatabase         db;
    UndoStack             us(db);
    Windows               windows;
    AssetsInfoMenuEntry entry(db, us, windows);

    REQUIRE(entry.getType() == "Assets");
    REQUIRE(entry.getLabel() == "Assets");
    REQUIRE(entry.getPath() == "Help/Assets");

    entry.click();
    REQUIRE(windows.getOpen().count("AssetsInfo") == 1);
}
#endif
