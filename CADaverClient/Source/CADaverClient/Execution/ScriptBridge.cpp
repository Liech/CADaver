#include "CADaverClient/Execution/ScriptBridge.h"

#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/FileReader.h"
#include "Core/Execution/Command.h"
#include "Core/Execution/CommandFactory.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Polyglot/Engine.h"
#include "Polyglot/Node.h"

#include <functional>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

ScriptBridge::ScriptBridge() {}

ScriptBridge::~ScriptBridge() {}

Polyglot::Node ScriptBridge::wrapWithWait(const Polyglot::Node& node, CommandSequencer& sequencer)
{
    if (node.isFunction())
    {
        std::function<Polyglot::Node(const Polyglot::Node&)> fn      = node.asFunction();
        std::function<Polyglot::Node(const Polyglot::Node&)> wrapped = [fn, &sequencer](const Polyglot::Node& arg) -> Polyglot::Node
        {
            sequencer.wait();
            return wrapWithWait(fn(arg), sequencer);
        };
        return Polyglot::Node(wrapped);
    }

    if (node.isMap())
    {
        std::map<std::string, Polyglot::Node> wrappedMap;
        for (const auto& entry : node.asMap())
        {
            wrappedMap[entry.first] = wrapWithWait(entry.second, sequencer);
        }
        return Polyglot::Node(wrappedMap);
    }

    if (node.isArray())
    {
        std::vector<Polyglot::Node> wrappedArray;
        wrappedArray.reserve(node.asArray().size());
        for (const Polyglot::Node& item : node.asArray())
        {
            wrappedArray.push_back(wrapWithWait(item, sequencer));
        }
        return Polyglot::Node(wrappedArray);
    }

    return node;
}

void ScriptBridge::bind(Polyglot::Engine& engine, CadaverClient& client)
{
    std::function<Polyglot::Node(const Polyglot::Node&)> executeCallback = [&client](const Polyglot::Node& input) -> Polyglot::Node
    {
        if (!input.isMap() || !input.contains("type") || !input["type"].isString())
        {
            throw std::runtime_error("Command must be a map containing a string 'type' field");
        }

        const std::string        type = input["type"].asString();
        std::unique_ptr<Command> cmd  = client.getGatedDatabase().getCommandFactory().create(type);
        if (!cmd)
        {
            throw std::runtime_error("Unknown command: " + type);
        }

        cmd->setInput(input);
        client.getCommandQueue().enqueue(input);
        return Polyglot::Node();
    };

    std::function<Polyglot::Node(const Polyglot::Node&)> readFileCallback = [](const Polyglot::Node& input) -> Polyglot::Node { return Polyglot::Node(FileReader::readBytes(input.asString())); };

    CommandSequencer&                sequencer = client.getSequencer();
    std::unique_ptr<ProjectReadView> readView  = client.getGatedDatabase().getReadView();

    std::map<std::string, Polyglot::Node> root;
    root["execute"]      = executeCallback;
    root["project"]      = wrapWithWait(readView->getProject().toAPI(), sequencer);
    root["workspace"]    = wrapWithWait(client.getWorkspace().toAPI(), sequencer);
    root["preferences"]  = wrapWithWait(client.getWorkspace().getPreferences().toAPI(), sequencer);
    root["selection"]    = wrapWithWait(client.getWorkspace().getSelection().toAPI(), sequencer);
    root["taskRegistry"] = wrapWithWait(client.getWorkspace().getTaskRegistry().toAPI(), sequencer);
    root["readFile"]     = readFileCallback;

    engine.setVar("cadaver", Polyglot::Node(root));
}

void ScriptBridge::execute(Polyglot::Engine& engine, CadaverClient& client, const std::string& script)
{
    bind(engine, client);
    engine.executeString(script);
    client.getSequencer().wait();
}

#ifdef ISTESTPROJECT
#include "Polyglot/Lua/LuaEngine.h"
#include "Polyglot/Python/PythonEngine.h"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("ScriptBridge/BindAndExecuteLua")
{
    CadaverClient            client;
    Polyglot::Lua::LuaEngine engine;
    ScriptBridge             bridge;

    bridge.bind(engine, client);
    engine.executeString("res = cadaver.execute({type = \"GenerateCube\", version = 1, assetGuid = \"11111111-1111-4111-8111-111111111101\", assetName = \"LuaCube\"})\n"
                         "count = cadaver.project.getAssetCount()\n"
                         "name = cadaver.project.getAsset({assetGuid = \"11111111-1111-4111-8111-111111111101\"}).getName()\n"
                         "hasPrefs = cadaver.preferences.getCamera ~= nil\n"
                         "hasSel = cadaver.selection.getEntries ~= nil\n"
                         "hasWs = cadaver.workspace.getPreferences ~= nil");
    CHECK(engine.getVar("res").isNull());
    CHECK(engine.getVar("count").asInt64() == 1);
    CHECK(engine.getVar("name").asString() == "LuaCube");
    CHECK(engine.getVar("hasPrefs").asBool());
    CHECK(engine.getVar("hasSel").asBool());
    CHECK(engine.getVar("hasWs").asBool());
}

TEST_CASE("ScriptBridge/BindAndExecutePython")
{
    CadaverClient                  client;
    Polyglot::Python::PythonEngine engine;
    ScriptBridge                   bridge;

    bridge.bind(engine, client);
    engine.executeString("res = cadaver[\"execute\"]({\"type\": \"GenerateCube\", \"version\": 1, \"assetGuid\": \"11111111-1111-4111-8111-111111111102\", \"assetName\": \"PyCube\"})\n"
                         "count = cadaver[\"project\"][\"getAssetCount\"]()\n"
                         "name = cadaver[\"project\"][\"getAsset\"]({\"assetGuid\": \"11111111-1111-4111-8111-111111111102\"})[\"getName\"]()\n");
    CHECK(engine.getVar("res").isNull());
    CHECK(engine.getVar("count").asInt64() == 1);
    CHECK(engine.getVar("name").asString() == "PyCube");
}

TEST_CASE("ScriptBridge/ExecuteConvenience")
{
    CadaverClient            client;
    Polyglot::Lua::LuaEngine engine;
    ScriptBridge             bridge;

    bridge.execute(engine, client, "cadaver.execute({type = \"GenerateCube\", version = 1, assetGuid = \"11111111-1111-4111-8111-111111111103\", assetName = \"FlushedCube\"})");
    CHECK(client.getCommandQueue().isEmpty());
    CHECK(client.getGatedDatabase().getReadView()->getProject().getAssetCount() == 1u);
}

TEST_CASE("ScriptBridge/ExecuteErrorThrowsLua")
{
    CadaverClient            client;
    Polyglot::Lua::LuaEngine engine;
    ScriptBridge             bridge;

    bridge.bind(engine, client);
    CHECK_THROWS_AS(engine.executeString("cadaver.execute({type = \"NonExistentCommand\", version = 1})"), std::runtime_error);
}

TEST_CASE("ScriptBridge/ExecuteErrorThrowsPython")
{
    CadaverClient                  client;
    Polyglot::Python::PythonEngine engine;
    ScriptBridge                   bridge;

    bridge.bind(engine, client);
    CHECK_THROWS(engine.executeString("cadaver[\"execute\"]({\"type\": \"NonExistentCommand\", \"version\": 1})"));
}

TEST_CASE("ScriptBridge/ZeroArgFunctionCallsWorkInLuaAndPython")
{
    std::function<Polyglot::Node(const Polyglot::Node&)> getValue = [](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(static_cast<int64_t>(42)); };

    Polyglot::Lua::LuaEngine luaEngine;
    luaEngine.setVar("getValue", getValue);
    luaEngine.executeString("res = getValue()");
    CHECK(luaEngine.getVar("res").asInt64() == 42);

    Polyglot::Python::PythonEngine pythonEngine;
    pythonEngine.setVar("getValue", getValue);
    pythonEngine.executeString("res = getValue()");
    CHECK(pythonEngine.getVar("res").asInt64() == 42);
}
#endif
