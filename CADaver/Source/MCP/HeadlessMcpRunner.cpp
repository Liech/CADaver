#include "MCP/HeadlessMcpRunner.h"

#include "CADaverClient/CadaverClient.h"
#include "CommandLineArgs.h"
#include "Core/MCP/McpPipeStream.h"
#include "Core/MCP/McpServer.h"
#include "Core/MCP/McpSocketServer.h"
#include "Windows/App/Console/SystemConsole.h"

#include <cstdlib>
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
    server.setCommandExecutor(
      [&client](const nlohmann::json& command) -> nlohmann::json
      {
          Polyglot::Node input(command);
          Polyglot::Node result = client.getCommandRouter().execute(input);
          return result.toJson();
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
