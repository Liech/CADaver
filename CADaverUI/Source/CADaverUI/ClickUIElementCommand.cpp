#include "ClickUIElementCommand.h"

#include "UIElement/Menu/MenuEntry.h"
#include "UIElement/UIElementFactory.h"
#include <stdexcept>

ClickUIElementCommand::ClickUIElementCommand(UIElementFactory& factory)
  : factory(factory)
{
}

ClickUIElementCommand::~ClickUIElementCommand() {}

std::string ClickUIElementCommand::getType() const
{
    return "ClickUIElement";
}

int ClickUIElementCommand::getVersion() const
{
    return 1;
}

std::string ClickUIElementCommand::getDescription() const
{
    return "Command: ClickUIElement\n"
           "Version: 1\n"
           "Purpose: Programmatically clicks a registered UI element or menu entry by type, path, or label.\n\n"
           "Input Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ClickUIElement\",\n"
           "  \"version\": 1,\n"
           "  \"target\": \"<string>\" // matches type (e.g. \"LoadAsset\", \"Undo\", \"ViewHome\"), path (\"File/Load\"), or label (\"Load...\")\n"
           "}\n\n"
           "Output Syntax (JSON):\n"
           "{\n"
           "  \"type\": \"ClickUIElement\",\n"
           "  \"version\": 1,\n"
           "  \"target\": \"<string>\",\n"
           "  \"matchedType\": \"<string>\"\n"
           "}";
}

void ClickUIElementCommand::setInput(const Polyglot::Node& node)
{
    target = node["target"].asString();
}

const std::string& ClickUIElementCommand::getTarget() const
{
    return target;
}

void ClickUIElementCommand::execute(Database& database)
{
    if (target.empty())
    {
        throw std::runtime_error(std::string("MissingTarget") + ": " + ("Missing 'target' parameter"));
    }

    auto allElements = factory.getAllElements();
    for (const auto& elem : allElements)
    {
        if (!elem)
        {
            continue;
        }

        bool matches = false;
        if (elem->getType() == target)
        {
            matches = true;
        }

        auto menuEntry = std::dynamic_pointer_cast<MenuEntry>(elem);
        if (menuEntry)
        {
            if (menuEntry->getPath() == target || menuEntry->getLabel() == target)
            {
                matches = true;
            }
        }

        if (matches)
        {
            elem->click();
            return;
        }
    }

    throw std::runtime_error(std::string("NotFound") + ": " + ("UIElement '" + target + "' not found"));
}

#ifdef ISTESTPROJECT
#include "CADaverClient/Execution/UndoStack.h"
#include "Core/Database/Database.h"
#include "Core/Execution/GatedDatabase.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ClickUIElementCommand/Execute")
{
    GatedDatabase    gatedDb;
    UndoStack        undoStack(gatedDb);
    Windows          windows;
    bool             quitFlag = false;
    UIElementFactory factory;
    factory.registerDefaults(gatedDb, undoStack, windows, quitFlag);

    ClickUIElementCommand cmd(factory);

    // Test empty target
    cmd.setInput({
      { "target", "" }
    });
    Database db;
    REQUIRE_THROWS_AS(cmd.execute(db), std::runtime_error);

    // Test click by type
    cmd.setInput({
      { "target", "Preferences" }
    });
    REQUIRE_NOTHROW(cmd.execute(db));
    REQUIRE(windows.getOpen().count("Preferences") == 1);

    // Test click by path
    cmd.setInput({
      { "target", "Help/About CADaver" }
    });
    REQUIRE_NOTHROW(cmd.execute(db));
    REQUIRE(windows.getOpen().count("About") == 1);

    // Test click non-existent
    cmd.setInput({
      { "target", "NonExistent" }
    });
    REQUIRE_THROWS_AS(cmd.execute(db), std::runtime_error);
}
#endif
