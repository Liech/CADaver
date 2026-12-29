#include "HeadlessMcpRunner.h"

#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/ScriptBridge.h"
#include "CommandLineArgs.h"
#include "Core/MCP/McpPipeStream.h"
#include "Core/MCP/McpServer.h"
#include "Core/MCP/McpSocketServer.h"
#include "Polyglot/Engine.h"
#include "Polyglot/Lua/LuaEngine.h"
#include "Polyglot/Node.h"
#include "Polyglot/Python/PythonEngine.h"
#include "Windows/App/Console/SystemConsole.h"

#include <cstdlib>
#include <iostream>
#include <memory>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

HeadlessMcpRunner::HeadlessMcpRunner() {}

HeadlessMcpRunner::~HeadlessMcpRunner() {}

int HeadlessMcpRunner::run(const CommandLineArgs& args)
{
    SystemConsole::setAvailable(false);

    CadaverClient  client;
    GatedDatabase& gatedDatabase = client.getGatedDatabase();
    if (args.isVerbose())
    {
        gatedDatabase.setLogCallback([](const std::string& msg) { std::cerr << msg << std::endl; });
    }
    else
    {
        gatedDatabase.setLogCallback(nullptr);
    }

    McpServer server(gatedDatabase);
    server.setScriptExecutor(
      [&client](const std::string& language, const std::string& script) -> nlohmann::json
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
          bridge.execute(*engine, client, script);

          nlohmann::json resultJson = nlohmann::json::object();
          try
          {
              Polyglot::Node resultNode = engine->getVar("result");
              if (!resultNode.isNull())
              {
                  resultJson = resultNode.toJson();
              }
          }
          catch (const std::exception&)
          {
          }
          return resultJson;
      });

    std::unique_ptr<McpSocketServer> socketServer;
    if (args.getPort() > 0)
    {
        socketServer = std::make_unique<McpSocketServer>(server);
        if (socketServer->start(args.getPort()))
        {
            std::cerr << "MCP Headless server listening on port " << socketServer->getPort() << std::endl;
        }
    }

    McpPipeStream pipeStream;
    std::string   line;
    while (pipeStream.readLine(line))
    {
        if (line.empty())
        {
            continue;
        }

        std::string response = server.handleMessage(line);
        if (!response.empty())
        {
            pipeStream.writeLine(response);
        }
    }

    return EXIT_SUCCESS;
}
