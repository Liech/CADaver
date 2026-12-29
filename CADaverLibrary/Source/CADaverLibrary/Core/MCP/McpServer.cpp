#include "Core/MCP/McpServer.h"

#include "Core/Database/Project.h"
#include "Core/Execution/Command.h"
#include "Core/Execution/CommandFactory.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Polyglot/Engine.h"
#include "Polyglot/Lua/LuaEngine.h"
#include "Polyglot/Node.h"
#include "Polyglot/Python/PythonEngine.h"
#include "Workspace/Search/Documentation/DocumentationLookup.h"

#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>

McpServer::McpServer(GatedDatabase& database)
  : gatedDatabase(database)
{
}

McpServer::~McpServer() {}

void McpServer::setCommandExecutor(std::function<nlohmann::json(const nlohmann::json&)> executor)
{
    commandExecutor = std::move(executor);
}

void McpServer::setInspectExecutor(std::function<nlohmann::json(const nlohmann::json&)> executor)
{
    inspectExecutor = std::move(executor);
}

void McpServer::setScriptExecutor(std::function<nlohmann::json(const std::string&, const std::string&)> executor)
{
    scriptExecutor = std::move(executor);
}

std::string McpServer::handleMessage(const std::string& rawJsonRpc)
{
    nlohmann::json request;
    try
    {
        request = nlohmann::json::parse(rawJsonRpc);
    }
    catch (const std::exception&)
    {
        return createErrorResponse(nullptr, -32700, "Parse error").dump();
    }

    if (!request.is_object())
    {
        return createErrorResponse(nullptr, -32600, "Invalid Request").dump();
    }

    if (!request.contains("method"))
    {
        return "";
    }

    std::string method = request["method"].get<std::string>();

    if (method == "notifications/initialized")
    {
        return "";
    }

    if (!request.contains("id"))
    {
        return "";
    }

    if (method == "initialize")
    {
        return handleInitialize(request).dump();
    }

    if (method == "ping")
    {
        return handlePing(request).dump();
    }

    if (method == "tools/list")
    {
        return handleToolsList(request).dump();
    }

    if (method == "tools/call")
    {
        return handleToolsCall(request).dump();
    }

    return createErrorResponse(request["id"], -32601, "Method not found: " + method).dump();
}

void McpServer::run(std::istream& in, std::ostream& out)
{
    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty())
        {
            continue;
        }

        if (line.back() == '\r')
        {
            line.pop_back();
        }

        std::string response = handleMessage(line);
        if (!response.empty())
        {
            out << response << "\n";
            out.flush();
        }
    }
}

nlohmann::json McpServer::handleInitialize(const nlohmann::json& request)
{
    std::string protocolVersion = "2024-11-05";
    if (request.contains("params") && request["params"].contains("protocolVersion"))
    {
        protocolVersion = request["params"]["protocolVersion"].get<std::string>();
    }

    nlohmann::json result = {
        { "protocolVersion",                                   protocolVersion },
        {    "capabilities",     { { "tools", { { "listChanged", false } } } } },
        {      "serverInfo", { { "name", "cadaver" }, { "version", "1.0.0" } } }
    };
    return createSuccessResponse(request["id"], result);
}

nlohmann::json McpServer::handlePing(const nlohmann::json& request)
{
    return createSuccessResponse(request["id"], nlohmann::json::object());
}

nlohmann::json McpServer::handleToolsList(const nlohmann::json& request)
{
    nlohmann::json tools = nlohmann::json::array();

    tools.push_back({
      {        "name",            "cadaver_execute_command"                      },
      { "description", "Execute any CADaver command by type name and parameters." },
      { "inputSchema",
       { { "type", "object" },
       { "properties",
       { { "type", { { "type", "string" }, { "description", "Command type name (e.g. LoadAsset, ClearProject)" } } },
       { "version", { { "type", "integer" }, { "description", "Command version (default 1)" } } } } },
       { "required", { "type" } } }                                              }
    });

    tools.push_back({
      {        "name",                                                  "cadaver_list_commands" },
      { "description", "List all available CADaver commands, their descriptions, and versions." },
      { "inputSchema",     { { "type", "object" }, { "properties", nlohmann::json::object() } } }
    });

    tools.push_back({
      {        "name",                                "cadaver_get_documentation"                      },
      { "description", "Retrieve full documentation and syntax for a command, concept, asset, or note." },
      { "inputSchema",
       { { "type", "object" },
       { "properties", { { "category", { { "type", "string" }, { "enum", { "Command", "Concept", "Asset", "Note" } } } }, { "name", { { "type", "string" }, { "description", "Entity name" } } } } },
       { "required", { "category", "name" } } }                                                        }
    });

    tools.push_back({
      {        "name",                                                                                                                              "cadaver_inspect" },
      { "description",                                                         "Inspect the current project or a specific asset via the read-only toAPI() interface." },
      { "inputSchema", { { "type", "object" }, { "properties", { { "assetGuid", { { "type", "string" }, { "description", "Optional asset GUID to inspect" } } } } } } }
    });

    tools.push_back({
      {        "name",                                                                                                                                     "cadaver_run_script"                      },
      { "description", "Execute a Python or Lua script with cadaver.execute, cadaver.project, cadaver.workspace, cadaver.preferences, cadaver.selection, cadaver.taskRegistry, and cadaver.readFile." },
      { "inputSchema",
       { { "type", "object" },
       { "properties",
       { { "language", { { "type", "string" }, { "enum", { "python", "lua" } } } },
       { "script", { { "type", "string" }, { "description", "Script source code. Assign variable 'result' to return JSON data." } } } } },
       { "required", { "language", "script" } } }                                                                                                                                                    }
    });

    const auto allCommands = gatedDatabase.getCommandFactory().getAllCommands();
    for (const auto& cmd : allCommands)
    {
        if (!cmd || cmd->isReadOnly())
        {
            continue;
        }

        tools.push_back({
          {        "name",                                                                                         cmd->getType() },
          { "description",                                                                                  cmd->getDescription() },
          { "inputSchema", { { "type", "object" }, { "properties", nlohmann::json::object() }, { "additionalProperties", true } } }
        });
    }

    nlohmann::json result = {
        { "tools", tools }
    };
    return createSuccessResponse(request["id"], result);
}

nlohmann::json McpServer::handleToolsCall(const nlohmann::json& request)
{
    const auto& params   = request.value("params", nlohmann::json::object());
    std::string toolName = params.value("name", "");
    auto        args     = params.value("arguments", nlohmann::json::object());

    if (toolName.empty())
    {
        return createErrorResponse(request["id"], -32602, "Missing tool name in params");
    }

    if (toolName == "cadaver_list_commands")
    {
        nlohmann::json commandsList = nlohmann::json::array();
        const auto     allCommands  = gatedDatabase.getCommandFactory().getAllCommands();
        for (const auto& cmd : allCommands)
        {
            if (cmd && !cmd->isReadOnly())
            {
                commandsList.push_back({
                  {        "type",        cmd->getType() },
                  {     "version",     cmd->getVersion() },
                  { "description", cmd->getDescription() }
                });
            }
        }

        nlohmann::json callResult = {
            { "content", { { { "type", "text" }, { "text", commandsList.dump(2) } } } },
            { "isError",                                                        false }
        };
        return createSuccessResponse(request["id"], callResult);
    }

    if (toolName == "cadaver_get_documentation")
    {
        const std::string                category = args.value("category", "Command");
        const std::string                name     = args.value("name", "");
        std::string                      content;
        std::string                      error;
        std::unique_ptr<ProjectReadView> readView   = gatedDatabase.getReadView();
        const bool                       ok         = readView && DocumentationLookup::lookup(readView->getProject(), category, name, content, error);
        nlohmann::json                   callResult = {
            { "content", { { { "type", "text" }, { "text", ok ? content : error } } } },
            { "isError",                                                          !ok }
        };
        return createSuccessResponse(request["id"], callResult);
    }

    if (toolName == "cadaver_inspect")
    {
        try
        {
            nlohmann::json inspectResult = executeInspect(args);
            nlohmann::json callResult    = {
                { "content", { { { "type", "text" }, { "text", inspectResult.dump(2) } } } },
                { "isError",                                                         false }
            };
            return createSuccessResponse(request["id"], callResult);
        }
        catch (const std::exception& exception)
        {
            nlohmann::json callResult = {
                { "content", { { { "type", "text" }, { "text", exception.what() } } } },
                { "isError",                                                     true }
            };
            return createSuccessResponse(request["id"], callResult);
        }
    }

    if (toolName == "cadaver_run_script")
    {
        const std::string language = args.value("language", "");
        const std::string script   = args.value("script", "");
        if ((language != "python" && language != "lua") || script.empty())
        {
            nlohmann::json callResult = {
                { "content", { { { "type", "text" }, { "text", "Parameters 'language' ('python' or 'lua') and non-empty 'script' are required." } } } },
                { "isError",                                                                                                                     true }
            };
            return createSuccessResponse(request["id"], callResult);
        }

        try
        {
            nlohmann::json scriptResult = executeScript(language, script);
            nlohmann::json callResult   = {
                { "content", { { { "type", "text" }, { "text", scriptResult.dump(2) } } } },
                { "isError",                                                        false }
            };
            return createSuccessResponse(request["id"], callResult);
        }
        catch (const std::exception& exception)
        {
            nlohmann::json callResult = {
                { "content", { { { "type", "text" }, { "text", exception.what() } } } },
                { "isError",                                                     true }
            };
            return createSuccessResponse(request["id"], callResult);
        }
    }

    nlohmann::json cmdPayload;
    if (toolName == "cadaver_execute_command")
    {
        if (args.contains("command") && args["command"].is_object())
        {
            cmdPayload = args["command"];
        }
        else
        {
            cmdPayload = args;
        }
    }
    else
    {
        cmdPayload         = args;
        cmdPayload["type"] = toolName;
    }

    if (!cmdPayload.contains("version"))
    {
        cmdPayload["version"] = 1;
    }

    nlohmann::json executionResult = executeJsonCommand(cmdPayload);

    bool isError = (executionResult.value("type", "") == "Error");

    nlohmann::json callResult = {
        { "content", { { { "type", "text" }, { "text", executionResult.dump(2) } } } },
        { "isError",                                                         isError }
    };
    return createSuccessResponse(request["id"], callResult);
}

nlohmann::json McpServer::executeJsonCommand(const nlohmann::json& command)
{
    if (commandExecutor)
    {
        return commandExecutor(command);
    }

    Polyglot::Node inputNode(command);
    Polyglot::Node resultNode = gatedDatabase.execute(inputNode);
    return resultNode.toJson();
}

nlohmann::json McpServer::executeInspect(const nlohmann::json& args)
{
    if (inspectExecutor)
    {
        return inspectExecutor(args);
    }

    std::unique_ptr<ProjectReadView> readView = gatedDatabase.getReadView();
    if (!readView)
    {
        throw std::runtime_error("Project read view is not available.");
    }

    Polyglot::Node projectApi = readView->getProject().toAPI();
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
}

nlohmann::json McpServer::executeScript(const std::string& language, const std::string& script)
{
    if (scriptExecutor)
    {
        return scriptExecutor(language, script);
    }

    std::unique_ptr<Polyglot::Engine> engine;
    if (language == "python")
    {
        engine = std::make_unique<Polyglot::Python::PythonEngine>();
    }
    else
    {
        engine = std::make_unique<Polyglot::Lua::LuaEngine>();
    }

    std::function<Polyglot::Node(const Polyglot::Node&)> executeCallback = [this](const Polyglot::Node& input) -> Polyglot::Node
    {
        Polyglot::Node result = gatedDatabase.execute(input);
        if (result.isMap() && result.contains("type") && result["type"].isString() && result["type"].asString() == "Error")
        {
            throw std::runtime_error(result["message"].asString());
        }
        return Polyglot::Node();
    };

    std::map<std::string, Polyglot::Node> root;
    root["execute"] = executeCallback;
    {
        std::unique_ptr<ProjectReadView> readView = gatedDatabase.getReadView();
        root["project"]                           = readView->getProject().toAPI();
    }
    engine->setVar("cadaver", Polyglot::Node(root));
    engine->executeString(script);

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
}

nlohmann::json McpServer::createErrorResponse(const nlohmann::json& id, int code, const std::string& message) const
{
    return {
        { "jsonrpc",                                        "2.0" },
        {      "id",                                           id },
        {   "error", { { "code", code }, { "message", message } } }
    };
}

nlohmann::json McpServer::createSuccessResponse(const nlohmann::json& id, const nlohmann::json& result) const
{
    return {
        { "jsonrpc",  "2.0" },
        {      "id",     id },
        {  "result", result }
    };
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("McpServer/Initialize")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string request  = R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2024-11-05"}})";
    std::string response = server.handleMessage(request);

    nlohmann::json json = nlohmann::json::parse(response);
    CHECK(json["jsonrpc"] == "2.0");
    CHECK(json["id"] == 1);
    CHECK(json["result"]["protocolVersion"] == "2024-11-05");
    CHECK(json["result"]["serverInfo"]["name"] == "cadaver");
}

TEST_CASE("McpServer/Ping")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string request  = R"({"jsonrpc":"2.0","id":"req-2","method":"ping"})";
    std::string response = server.handleMessage(request);

    nlohmann::json json = nlohmann::json::parse(response);
    CHECK(json["id"] == "req-2");
    CHECK(json["result"].is_object());
}

TEST_CASE("McpServer/InitializedNotificationReturnsEmpty")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string notification = R"({"jsonrpc":"2.0","method":"notifications/initialized"})";
    std::string response     = server.handleMessage(notification);

    CHECK(response.empty());
}

TEST_CASE("McpServer/ToolsListContainsCommands")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string request  = R"({"jsonrpc":"2.0","id":3,"method":"tools/list"})";
    std::string response = server.handleMessage(request);

    nlohmann::json json = nlohmann::json::parse(response);
    CHECK(json["result"].contains("tools"));
    const auto& tools = json["result"]["tools"];
    CHECK(tools.size() >= 5);

    bool foundClearProject  = false;
    bool foundInspect       = false;
    bool foundRunScript     = false;
    bool foundGetAssetCount = false;
    for (const auto& tool : tools)
    {
        const std::string name = tool["name"].get<std::string>();
        if (name == "ClearProject")
        {
            foundClearProject = true;
        }
        else if (name == "cadaver_inspect")
        {
            foundInspect = true;
        }
        else if (name == "cadaver_run_script")
        {
            foundRunScript = true;
        }
        else if (name == "GetAssetCount")
        {
            foundGetAssetCount = true;
        }
    }
    CHECK(foundClearProject);
    CHECK(foundInspect);
    CHECK(foundRunScript);
    CHECK_FALSE(foundGetAssetCount);
}

TEST_CASE("McpServer/ToolsCallInspect")
{
    GatedDatabase database;
    McpServer     server(database);

    const std::string guid = "11111111-1111-4111-8111-111111111201";
    database.execute(Polyglot::Node({
      {      "type", "GenerateCube" },
      {   "version",              1 },
      { "assetGuid",           guid },
      { "assetName",      "McpCube" }
    }));

    std::string    projectReq = R"({"jsonrpc":"2.0","id":20,"method":"tools/call","params":{"name":"cadaver_inspect","arguments":{}}})";
    nlohmann::json projResp   = nlohmann::json::parse(server.handleMessage(projectReq));
    CHECK(projResp["result"]["isError"] == false);
    nlohmann::json projData = nlohmann::json::parse(projResp["result"]["content"][0]["text"].get<std::string>());
    CHECK(projData["assetCount"] == 1);

    std::string    assetReq  = R"({"jsonrpc":"2.0","id":21,"method":"tools/call","params":{"name":"cadaver_inspect","arguments":{"assetGuid":"11111111-1111-4111-8111-111111111201"}}})";
    nlohmann::json assetResp = nlohmann::json::parse(server.handleMessage(assetReq));
    CHECK(assetResp["result"]["isError"] == false);
    CHECK(assetResp["result"]["content"][0]["text"].get<std::string>().find("getName") != std::string::npos);
}

TEST_CASE("McpServer/ToolsCallRunScriptLuaAndPython")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string luaReq =
      R"({"jsonrpc":"2.0","id":22,"method":"tools/call","params":{"name":"cadaver_run_script","arguments":{"language":"lua","script":"cadaver.execute({type='GenerateCube',version=1,assetGuid='11111111-1111-4111-8111-111111111202',assetName='LuaMcpCube'})\nresult = {count = cadaver.project.getAssetCount()}"}}})";
    nlohmann::json luaResp = nlohmann::json::parse(server.handleMessage(luaReq));
    CHECK(luaResp["result"]["isError"] == false);
    nlohmann::json luaData = nlohmann::json::parse(luaResp["result"]["content"][0]["text"].get<std::string>());
    CHECK(luaData["count"] == 1);

    std::string pyReq =
      R"({"jsonrpc":"2.0","id":23,"method":"tools/call","params":{"name":"cadaver_run_script","arguments":{"language":"python","script":"result = {'count': cadaver['project']['getAssetCount']()}"}}})";
    nlohmann::json pyResp = nlohmann::json::parse(server.handleMessage(pyReq));
    CHECK(pyResp["result"]["isError"] == false);
    nlohmann::json pyData = nlohmann::json::parse(pyResp["result"]["content"][0]["text"].get<std::string>());
    CHECK(pyData["count"] == 1);
}

TEST_CASE("McpServer/ToolsCallClearProject")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string request  = R"({"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"ClearProject","arguments":{}}})";
    std::string response = server.handleMessage(request);

    nlohmann::json json = nlohmann::json::parse(response);
    CHECK(json["id"] == 4);
    CHECK(json["result"]["isError"] == false);
    CHECK(json["result"]["content"].is_array());
    CHECK(json["result"]["content"][0]["type"] == "text");
}

TEST_CASE("McpServer/ToolsCallExecuteCommand")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string request  = R"({"jsonrpc":"2.0","id":5,"method":"tools/call","params":{"name":"cadaver_execute_command","arguments":{"type":"ClearProject"}}})";
    std::string response = server.handleMessage(request);

    nlohmann::json json = nlohmann::json::parse(response);
    CHECK(json["id"] == 5);
    CHECK(json["result"]["isError"] == false);
}

TEST_CASE("McpServer/ToolsCallListCommands")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string request  = R"({"jsonrpc":"2.0","id":6,"method":"tools/call","params":{"name":"cadaver_list_commands","arguments":{}}})";
    std::string response = server.handleMessage(request);

    nlohmann::json json = nlohmann::json::parse(response);
    CHECK(json["id"] == 6);
    CHECK(json["result"]["isError"] == false);
}

TEST_CASE("McpServer/ToolsCallGetDocumentation")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string request  = R"({"jsonrpc":"2.0","id":7,"method":"tools/call","params":{"name":"cadaver_get_documentation","arguments":{"category":"Command","name":"ClearProject"}}})";
    std::string response = server.handleMessage(request);

    nlohmann::json json = nlohmann::json::parse(response);
    CHECK(json["id"] == 7);
    CHECK(json["result"]["isError"] == false);
}

TEST_CASE("McpServer/CustomExecutor")
{
    GatedDatabase database;
    McpServer     server(database);

    bool customExecuted = false;
    server.setCommandExecutor(
      [&customExecuted](const nlohmann::json&) -> nlohmann::json
      {
          customExecuted = true;
          return {
              {    "type", "ClearProject" },
              { "version",              1 }
          };
      });

    std::string request  = R"({"jsonrpc":"2.0","id":8,"method":"tools/call","params":{"name":"ClearProject","arguments":{}}})";
    std::string response = server.handleMessage(request);

    nlohmann::json json = nlohmann::json::parse(response);
    CHECK(customExecuted);
    CHECK(json["result"]["isError"] == false);
}

TEST_CASE("McpServer/MethodNotFound")
{
    GatedDatabase database;
    McpServer     server(database);

    std::string request  = R"({"jsonrpc":"2.0","id":9,"method":"unknownMethod"})";
    std::string response = server.handleMessage(request);

    nlohmann::json json = nlohmann::json::parse(response);
    CHECK(json.contains("error"));
    CHECK(json["error"]["code"] == -32601);
}

TEST_CASE("McpServer/StreamRun")
{
    GatedDatabase database;
    McpServer     server(database);

    std::stringstream input;
    input << "{\"jsonrpc\":\"2.0\",\"id\":10,\"method\":\"ping\"}\r\n";
    std::stringstream output;

    server.run(input, output);

    nlohmann::json json = nlohmann::json::parse(output.str());
    CHECK(json["id"] == 10);
    CHECK(json.contains("result"));
}
#endif
