#include "Windows/App/ScriptWindow.h"

#include "CADaverClient/Execution/Defer.h"

#include "CADaverClient/Execution/ScriptBridge.h"
#include "Core/Execution/GatedDatabase.h"
#include "Polyglot/Lua/LuaEngine.h"
#include "Polyglot/Python/PythonEngine.h"
#include "Windows/App/Console/ConsoleWindow.h"
#include "Windows/Windows.h"

#include <cstring>
#include <imgui.h>

ScriptWindow::ScriptWindow()
{
    scriptBuffer.resize(65536, '\0');
}

ScriptWindow::~ScriptWindow() {}

std::string ScriptWindow::getType() const
{
    return "Script";
}

std::string ScriptWindow::getDescription() const
{
    return "Window: Script\n"
           "Title: Script Runner\n"
           "Purpose: Executes Python or Lua scripts against the database using Polyglot engines and the cadaver root API (cadaver.execute, cadaver.project, cadaver.workspace, cadaver.preferences, "
           "cadaver.selection, cadaver.taskRegistry, cadaver.readFile).\n\n"
           "Parameters:\n"
           "  - Language: ComboBox selecting Python or Lua\n"
           "  - Script: Multi-line text editor for script input\n"
           "  - Run: Button executing the script synchronously\n"
           "  - Console: Button opening the in-program Console window\n\n"
           "Dispatched Command: Dynamic based on cadaver.execute() invocations inside the script";
}

void ScriptWindow::setScript(const std::string& script)
{
    scriptText = script;
    if (scriptBuffer.size() <= script.size())
    {
        scriptBuffer.resize(script.size() + 1024, '\0');
    }

    std::memcpy(scriptBuffer.data(), script.data(), script.size());
    scriptBuffer[script.size()] = '\0';
}

const std::string& ScriptWindow::getScript() const
{
    return scriptText;
}

void ScriptWindow::setLanguage(int index)
{
    selectedLanguage = index;
}

int ScriptWindow::getLanguage() const
{
    return selectedLanguage;
}

const std::string& ScriptWindow::getOutput() const
{
    return outputMessage;
}

bool ScriptWindow::hasExecutionError() const
{
    return hasError;
}

void ScriptWindow::runScript()
{
    scriptText = std::string(scriptBuffer.data());

    std::shared_ptr<ConsoleWindow> console;
    if (hasWindows())
    {
        console = std::dynamic_pointer_cast<ConsoleWindow>(getWindows().get("Console"));
    }

    if (!hasGatedDatabase() || !hasWindows() || !getWindows().getClient())
    {
        outputMessage = "Error: Database not available.";
        hasError      = true;
        if (console)
        {
            console->logError(outputMessage);
        }
        return;
    }

    if (console)
    {
        console->log(std::string("[Script] Running ") + (selectedLanguage == 0 ? "Python" : "Lua") + " script...");
    }

    try
    {
        ScriptBridge bridge;
        if (selectedLanguage == 0)
        {
            Polyglot::Python::PythonEngine engine;
            bridge.execute(engine, *getWindows().getClient(), scriptText);
        }
        else
        {
            Polyglot::Lua::LuaEngine engine;
            bridge.execute(engine, *getWindows().getClient(), scriptText);
        }

        outputMessage = "Execution completed successfully.";
        hasError      = false;
        if (console)
        {
            console->log("[Script] Execution completed successfully.");
        }
    }
    catch (const std::exception& exception)
    {
        outputMessage = std::string("Error: ") + exception.what();
        hasError      = true;
        if (console)
        {
            console->logError(std::string("[Script Error] ") + exception.what());
        }
    }
}

void ScriptWindow::renderControls()
{
    const char* languages = "Python\0Lua\0\0";
    ImGui::Combo("Language", &selectedLanguage, languages);

    ImGui::SameLine();
    if (ImGui::Button("Run", ImVec2(80.0f, 0.0f)))
    {
        if (hasDefer())
        {
            getDefer().defer([this]() { runScript(); });
        }
        else
        {
            runScript();
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Console", ImVec2(80.0f, 0.0f)))
    {
        if (hasWindows())
        {
            getWindows().open("Console");
        }
    }
}

void ScriptWindow::renderEditor()
{
    float reservedHeight = outputMessage.empty() ? 10.0f : 35.0f;
    ImGui::InputTextMultiline("##ScriptCode", scriptBuffer.data(), scriptBuffer.size(), ImVec2(-1.0f, -reservedHeight));
    scriptText = std::string(scriptBuffer.data());
}

void ScriptWindow::renderOutput()
{
    if (outputMessage.empty())
    {
        return;
    }

    ImGui::Separator();
    if (hasError)
    {
        ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s", outputMessage.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("Copy Error"))
        {
            ImGui::SetClipboardText(outputMessage.c_str());
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("View Details in Console"))
        {
            if (hasWindows())
            {
                getWindows().open("Console");
            }
        }
    }
    else
    {
        ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "%s", outputMessage.c_str());
    }
}

void ScriptWindow::render()
{
    if (!isOpen())
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2(600.0f, 400.0f), ImGuiCond_FirstUseEver);
    if (beginWindow("Script Runner"))
    {
        handleEscapeClose();
        renderControls();
        renderEditor();
        renderOutput();
    }
    ImGui::End();
}

#ifdef ISTESTPROJECT
#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/Defer.h"
#include "Windows/Windows.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ScriptWindow/DefaultState")
{
    ScriptWindow window;
    CHECK(window.getType() == "Script");
    CHECK(window.getLanguage() == 0);
    CHECK(window.getScript().empty());
    CHECK(window.getOutput().empty());
    CHECK(!window.hasExecutionError());
}

TEST_CASE("ScriptWindow/SetScriptAndLanguage")
{
    ScriptWindow window;
    window.setLanguage(1);
    CHECK(window.getLanguage() == 1);

    std::string testScript = "cadaver.execute({type = \"ClearProject\"})";
    window.setScript(testScript);
    CHECK(window.getScript() == testScript);
}

TEST_CASE("ScriptWindow/RunWithoutDatabase")
{
    ScriptWindow window;
    window.setScript("test");
    window.runScript();
    CHECK(window.hasExecutionError());
    CHECK(window.getOutput() == "Error: Database not available.");
}

TEST_CASE("ScriptWindow/RunWithDatabaseLua")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);

    ScriptWindow window;
    window.setInput(client.getGatedDatabase(), client.getDefer(), windows);
    window.setLanguage(1);
    window.setScript("cadaver.execute({type = \"ClearProject\", version = 1})");
    window.runScript();

    CHECK(!window.hasExecutionError());
    CHECK(window.getOutput() == "Execution completed successfully.");
}

TEST_CASE("ScriptWindow/RunWithDatabasePython")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);

    ScriptWindow window;
    window.setInput(client.getGatedDatabase(), client.getDefer(), windows);
    window.setLanguage(0);
    window.setScript("cadaver[\"execute\"]({\"type\": \"ClearProject\", \"version\": 1})");
    window.runScript();

    CHECK(!window.hasExecutionError());
    CHECK(window.getOutput() == "Execution completed successfully.");
}

TEST_CASE("ScriptWindow/RunWithConsoleLogging")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);

    windows.open("Console");
    auto console = std::dynamic_pointer_cast<ConsoleWindow>(windows.get("Console"));
    REQUIRE(console != nullptr);

    ScriptWindow window;
    window.setInput(client.getGatedDatabase(), client.getDefer(), windows);
    window.setLanguage(1);
    window.setScript("cadaver.execute({type = \"ClearProject\", version = 1})");
    window.runScript();

    CHECK(!window.hasExecutionError());
    CHECK(console->getMessageCount() >= 2);
}
#endif
