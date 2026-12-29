#include "InteractiveMcpRunner.h"

#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/CommandSequencer.h"
#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/Execution/ScriptBridge.h"
#include "Cadaver.h"
#include "CommandLineArgs.h"
#include "Core/Execution/ErrorResult.h"
#include "Core/Execution/ProjectReadView.h"
#include "Core/MCP/McpServer.h"
#include "Polyglot/Engine.h"
#include "Polyglot/Lua/LuaEngine.h"
#include "Polyglot/Node.h"
#include "Polyglot/Python/PythonEngine.h"
#include "Vulcant/Interface/VulcantDevice.h"
#include "Vulcant/Interface/VulcantWindow.h"
#include "Vulcant/VulcantV/VulcantVDevice.h"
#include "Vulcant/Wrapper/Window.h"
#include "Windows/App/Console/SystemConsole.h"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <future>
#include <iostream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

InteractiveMcpRunner::InteractiveMcpRunner() {}

InteractiveMcpRunner::~InteractiveMcpRunner()
{
    stopMcpListener();
}

int InteractiveMcpRunner::run(const CommandLineArgs& args)
{
    SystemConsole::setAvailable(false);

    CadaverClient  startupClient;
    GatedDatabase& startupDatabase = startupClient.getGatedDatabase();
    if (args.isVerbose())
    {
        startupDatabase.setLogCallback([](const std::string& msg) { std::cerr << msg << std::endl; });
    }
    else
    {
        startupDatabase.setLogCallback(nullptr);
    }

    McpServer mcpServer(startupDatabase);

    std::atomic<Cadaver*> activeApp{ nullptr };
    std::atomic<bool>     startupInProgress{ true };

    mcpServer.setCommandExecutor(
      [&activeApp, &startupInProgress, &startupClient](const nlohmann::json& command) -> nlohmann::json
      {
          while (startupInProgress.load() && activeApp.load() == nullptr)
          {
              std::this_thread::sleep_for(std::chrono::milliseconds(10));
          }

          auto runCommand = [&command](CommandSequencer& sequencer) -> nlohmann::json
          {
              const std::string commandType = command.value("type", "");
              try
              {
                  Polyglot::Node input(command);
                  sequencer.submitAndExecute(input);
                  return {
                      { "ok", true }
                  };
              }
              catch (const std::exception& e)
              {
                  return ErrorResult(commandType, "Error", e.what()).toJson();
              }
          };

          if (activeApp.load() != nullptr)
          {
              Cadaver* app     = activeApp.load();
              auto     promise = std::make_shared<std::promise<nlohmann::json>>();
              auto     future  = promise->get_future();

              app->getClient().getDefer().defer([app, runCommand, promise]() { promise->set_value(runCommand(app->getClient().getSequencer())); });

              return future.get();
          }

          return runCommand(startupClient.getSequencer());
      });

    mcpServer.setInspectExecutor(
      [&activeApp, &startupInProgress, &startupClient](const nlohmann::json& args) -> nlohmann::json
      {
          while (startupInProgress.load() && activeApp.load() == nullptr)
          {
              std::this_thread::sleep_for(std::chrono::milliseconds(10));
          }

          auto runInspect = [&args](CadaverClient& targetClient) -> nlohmann::json
          {
              targetClient.getSequencer().wait();
              std::unique_ptr<ProjectReadView> readView   = targetClient.getGatedDatabase().getReadView();
              Polyglot::Node                   projectApi = readView->getProject().toAPI();
              if (args.contains("assetGuid") && args["assetGuid"].is_string())
              {
                  const std::string assetGuid = args["assetGuid"].get<std::string>();
                  if (!assetGuid.empty())
                  {
                      Polyglot::Node assetInput({
                        { "assetGuid", assetGuid }
                      });
                      return projectApi["getAsset"].asFunction()(assetInput).toJson();
                  }
              }
              return projectApi["inspect"].asFunction()(Polyglot::Node()).toJson();
          };

          if (activeApp.load() != nullptr)
          {
              Cadaver* app     = activeApp.load();
              auto     promise = std::make_shared<std::promise<nlohmann::json>>();
              auto     future  = promise->get_future();

              app->getClient().getDefer().defer(
                [app, runInspect, promise]()
                {
                    try
                    {
                        promise->set_value(runInspect(app->getClient()));
                    }
                    catch (const std::exception&)
                    {
                        promise->set_exception(std::current_exception());
                    }
                });

              return future.get();
          }

          return runInspect(startupClient);
      });

    mcpServer.setScriptExecutor(
      [&activeApp, &startupInProgress, &startupClient](const std::string& language, const std::string& script) -> nlohmann::json
      {
          while (startupInProgress.load() && activeApp.load() == nullptr)
          {
              std::this_thread::sleep_for(std::chrono::milliseconds(10));
          }

          auto runScript = [&language, &script](CadaverClient& targetClient) -> nlohmann::json
          {
              std::unique_ptr<Polyglot::Engine> engine;
              if (language == "python")
              {
                  engine = std::make_unique<Polyglot::Python::PythonEngine>();
              }
              else
              {
                  engine = std::make_unique<Polyglot::Lua::LuaEngine>();
              }

              ScriptBridge bridge;
              engine->setVar("result", Polyglot::Node());
              bridge.execute(*engine, targetClient, script);

              Polyglot::Node resultNode = engine->getVar("result");
              if (!resultNode.isNull())
              {
                  return resultNode.toJson();
              }
              return nlohmann::json::object();
          };

          if (activeApp.load() != nullptr)
          {
              Cadaver* app     = activeApp.load();
              auto     promise = std::make_shared<std::promise<nlohmann::json>>();
              auto     future  = promise->get_future();

              app->getClient().getDefer().defer(
                [app, runScript, promise]()
                {
                    try
                    {
                        promise->set_value(runScript(app->getClient()));
                    }
                    catch (const std::exception&)
                    {
                        promise->set_exception(std::current_exception());
                    }
                });

              return future.get();
          }

          return runScript(startupClient);
      });

    startMcpListener(mcpServer);

    try
    {
        auto                              windowExtensions = Vulcant::Wrapper::Window::getVulkanExtensions();
        Vulcant::VulcantV::VulcantVDevice device(windowExtensions);
        {
            Cadaver app(device, glm::ivec2(1280, 720));

            if (args.isVerbose())
            {
                app.getClient().getGatedDatabase().setLogCallback([](const std::string& msg) { std::cerr << msg << std::endl; });
            }
            else
            {
                app.getClient().getGatedDatabase().setLogCallback(nullptr);
            }

            activeApp.store(&app);
            startupInProgress.store(false);

            auto& window = app.getWindow();
            while (!window.isClosed() && !app.isQuitRequested())
            {
                window.tick();
            }

            activeApp.store(nullptr);
            stopMcpListener();
        }
    }
    catch (const std::exception& e)
    {
        startupInProgress.store(false);
        std::cerr << "Interactive MCP error: " << e.what() << std::endl;
        stopMcpListener();
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

void InteractiveMcpRunner::startMcpListener(McpServer& mcpServer)
{
    running   = true;
    mcpThread = std::make_unique<std::thread>(
      [this, &mcpServer]()
      {
          std::string line;
          while (running && pipeStream.readLine(line))
          {
              if (line.empty())
              {
                  continue;
              }

              std::string response = mcpServer.handleMessage(line);
              if (!response.empty())
              {
                  std::lock_guard<std::mutex> lock(outputMutex);
                  pipeStream.writeLine(response);
              }
          }
      });
}

void InteractiveMcpRunner::stopMcpListener()
{
    running = false;
    if (mcpThread && mcpThread->joinable())
    {
        mcpThread->detach();
    }
}
