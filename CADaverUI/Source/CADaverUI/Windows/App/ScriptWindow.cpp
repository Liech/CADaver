#include "Windows/App/ScriptWindow.h"

#include "CADacomb/Core/Util/ProgressBar.h"
#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/Execution/ScriptBridge.h"
#include "Core/Execution/GatedDatabase.h"
#include "Polyglot/Lua/LuaEngine.h"
#include "Polyglot/Python/PythonEngine.h"
#include "Windows/App/Console/ConsoleWindow.h"
#include "Windows/Windows.h"

#include <imgui.h>
#include <imgui_stdlib.h>

ScriptWindow::ScriptWindow()
  : alive(std::make_shared<std::atomic<bool>>(true))
{
}

ScriptWindow::~ScriptWindow()
{
    if (alive)
    {
        alive->store(false);
    }
    if (running && !activeTaskGuid.isEmpty())
    {
        CADacomb::ProgressBar::cancel(activeTaskGuid);
    }
}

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
           "  - Run: Button executing the script asynchronously in a background task\n"
           "  - Cancel: Button requesting cancellation of a running script\n"
           "  - Console: Button opening the in-program Console window\n\n"
           "Dispatched Command: Dynamic based on cadaver.execute() invocations inside the script";
}

void ScriptWindow::setScript(const std::string& script)
{
    scriptText = script;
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

bool ScriptWindow::isRunning() const
{
    return running;
}

void ScriptWindow::cancelScript()
{
    if (running && !activeTaskGuid.isEmpty())
    {
        CADacomb::ProgressBar::cancel(activeTaskGuid);
    }
}

void ScriptWindow::runScriptAsync()
{
    if (running)
    {
        return;
    }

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

    CadaverClient*    client     = getWindows().getClient();
    const std::string scriptCopy = scriptText;
    const int         lang       = selectedLanguage;
    const std::string langLabel  = (lang == 0) ? "Python" : "Lua";

    running       = true;
    hasError      = false;
    outputMessage = "Running script...";
    if (console)
    {
        console->log("[Script] Running " + langLabel + " script...");
    }

    struct RunResult
    {
        bool        hasError = false;
        std::string message;
    };

    auto result    = std::make_shared<RunResult>();
    auto aliveFlag = alive;

    activeTaskGuid = client->getWorkspace().getTaskRegistry().runAsync(
      "RunScript",
      langLabel + " Script",
      [client, scriptCopy, lang, langLabel, result]()
      {
          CADacomb::ProgressBar progressBar(1u, langLabel + " Script");
          try
          {
              ScriptBridge bridge;
              auto         isCanceled = [&progressBar]() { return progressBar.isCanceled(); };
              if (lang == 0)
              {
                  Polyglot::Python::PythonEngine engine;
                  bridge.execute(engine, *client, scriptCopy, isCanceled);
              }
              else
              {
                  Polyglot::Lua::LuaEngine engine;
                  bridge.execute(engine, *client, scriptCopy, isCanceled);
              }
              result->hasError = false;
              result->message  = "Execution completed successfully.";
          }
          catch (const std::exception& exception)
          {
              result->hasError = true;
              result->message  = exception.what();
          }
          progressBar.addProgress(1u);
      },
      [this, aliveFlag, result]()
      {
          if (!aliveFlag || !aliveFlag->load())
          {
              return;
          }

          running        = false;
          activeTaskGuid = CADacomb::GUID();
          hasError       = result->hasError;
          outputMessage  = hasError ? ("Error: " + result->message) : result->message;

          if (hasWindows())
          {
              auto consoleWin = std::dynamic_pointer_cast<ConsoleWindow>(getWindows().get("Console"));
              if (consoleWin)
              {
                  if (hasError)
                  {
                      consoleWin->logError("[Script Error] " + result->message);
                  }
                  else
                  {
                      consoleWin->log("[Script] Execution completed successfully.");
                  }
              }
          }
      });
}

void ScriptWindow::runScript()
{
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
    if (running)
    {
        ImGui::BeginDisabled();
    }
    ImGui::Combo("Language", &selectedLanguage, languages);
    if (running)
    {
        ImGui::EndDisabled();
    }

    ImGui::SameLine();
    if (running)
    {
        if (ImGui::Button("Cancel", ImVec2(80.0f, 0.0f)))
        {
            cancelScript();
        }
    }
    else
    {
        if (ImGui::Button("Run", ImVec2(80.0f, 0.0f)))
        {
            runScriptAsync();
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
    ImGui::InputTextMultiline("##ScriptCode", &scriptText, ImVec2(-1.0f, -reservedHeight));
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

#include "Core/Database/Project.h"
#include "Core/Execution/ProjectReadView.h"
#include <chrono>
#include <thread>

TEST_CASE("ScriptWindow/RunAsyncLuaAndPythonWithMainLoopPump")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);

    ScriptWindow window;
    window.setInput(client.getGatedDatabase(), client.getDefer(), windows);

    auto pumpUntilDone = [&]()
    {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (window.isRunning() && std::chrono::steady_clock::now() < deadline)
        {
            client.getDefer().process();
            client.getCommandQueue().process(client.getSequencer());
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        REQUIRE_FALSE(window.isRunning());
    };

    window.setLanguage(1);
    window.setScript("cadaver.execute({type = \"GenerateCube\", version = 1, assetGuid = \"33333333-3333-4333-8333-333333333301\", assetName = \"WinLuaCube\"})\n"
                     "assert(cadaver.project.getAssetCount() == 1)");
    window.runScriptAsync();
    CHECK(window.isRunning());
    pumpUntilDone();
    CHECK_FALSE(window.hasExecutionError());
    CHECK(window.getOutput() == "Execution completed successfully.");

    window.setLanguage(0);
    window.setScript("cadaver[\"execute\"]({\"type\": \"GenerateCube\", \"version\": 1, \"assetGuid\": \"33333333-3333-4333-8333-333333333302\", \"assetName\": \"WinPyCube\"})\n"
                     "assert cadaver[\"project\"][\"getAssetCount\"]() == 2");
    window.runScriptAsync();
    CHECK(window.isRunning());
    pumpUntilDone();
    CHECK_FALSE(window.hasExecutionError());
    CHECK(window.getOutput() == "Execution completed successfully.");
}

TEST_CASE("ScriptWindow/RunAsyncReportsRuntimeError")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);

    ScriptWindow window;
    window.setInput(client.getGatedDatabase(), client.getDefer(), windows);
    window.setLanguage(1);
    window.setScript("cadaver.execute({type = \"NonExistent\", version = 1})");
    window.runScriptAsync();

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (window.isRunning() && std::chrono::steady_clock::now() < deadline)
    {
        client.getDefer().process();
        client.getCommandQueue().process(client.getSequencer());
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    REQUIRE_FALSE(window.isRunning());
    CHECK(window.hasExecutionError());
    CHECK(window.getOutput().find("Error:") == 0);
}

TEST_CASE("ScriptWindow/RunAsyncCancelStopsScript")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);

    ScriptWindow window;
    window.setInput(client.getGatedDatabase(), client.getDefer(), windows);
    window.setLanguage(1);
    window.setScript("for i = 1, 50 do\n"
                     "  cadaver.execute({type = \"GenerateCube\", version = 1, assetGuid = string.format(\"55555555-5555-4555-8555-%012d\", i), assetName = \"WinCancel\" .. i})\n"
                     "  cadaver.project.getAssetCount()\n"
                     "end");
    window.runScriptAsync();

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (window.isRunning() && std::chrono::steady_clock::now() < deadline)
    {
        client.getDefer().process();
        client.getCommandQueue().process(client.getSequencer());
        if (client.getGatedDatabase().getReadView()->getProject().getAssetCount() >= 1u)
        {
            window.cancelScript();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    REQUIRE_FALSE(window.isRunning());
    CHECK(window.hasExecutionError());
    CHECK(window.getOutput().find("canceled") != std::string::npos);
    CHECK(client.getGatedDatabase().getReadView()->getProject().getAssetCount() < 50u);
}

TEST_CASE("ScriptWindow/RunAsyncReportsExecuteRuntimeError")
{
    CadaverClient client;
    Windows       windows;
    windows.setClient(client);

    ScriptWindow window;
    window.setInput(client.getGatedDatabase(), client.getDefer(), windows);
    window.setLanguage(1);
    window.setScript("cadaver.execute({type = \"RenameAsset\", version = 1, asset = \"99999999-9999-4999-8999-999999999999\", name = \"Nope\"})");
    window.runScriptAsync();

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (window.isRunning() && std::chrono::steady_clock::now() < deadline)
    {
        client.getDefer().process();
        client.getCommandQueue().process(client.getSequencer());
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    REQUIRE_FALSE(window.isRunning());
    CHECK(window.hasExecutionError());
    CHECK(window.getOutput().find("Error:") == 0);
}
#endif
