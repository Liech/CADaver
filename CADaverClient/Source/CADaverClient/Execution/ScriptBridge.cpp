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

std::function<void()> ScriptBridge::makeFlushPending(CadaverClient& client, const std::shared_ptr<std::vector<std::future<void>>>& pendingFutures, const std::function<bool()>& isCanceled)
{
    return [&client, pendingFutures, isCanceled]()
    {
        if (isCanceled && isCanceled())
        {
            throw std::runtime_error("Script execution canceled");
        }

        client.getSequencer().wait();

        std::vector<std::future<void>> toCheck;
        toCheck.swap(*pendingFutures);
        std::exception_ptr firstError;
        for (std::future<void>& f : toCheck)
        {
            if (f.valid())
            {
                try
                {
                    f.get();
                }
                catch (const std::exception&)
                {
                    if (!firstError)
                    {
                        firstError = std::current_exception();
                    }
                }
            }
        }
        if (firstError)
        {
            std::rethrow_exception(firstError);
        }
    };
}

Polyglot::Node ScriptBridge::wrapWithWait(const Polyglot::Node& node, CadaverClient& client, const std::function<void()>& flushPending)
{
    if (node.isFunction())
    {
        std::function<Polyglot::Node(const Polyglot::Node&)> fn      = node.asFunction();
        std::function<Polyglot::Node(const Polyglot::Node&)> wrapped = [fn, &client, flushPending](const Polyglot::Node& arg) -> Polyglot::Node
        {
            flushPending();
            Polyglot::Node result;
            {
                std::unique_ptr<ProjectReadView> readLock = client.getGatedDatabase().getReadView();
                result                                    = fn(arg);
            }
            return wrapWithWait(result, client, flushPending);
        };
        return Polyglot::Node(wrapped);
    }

    if (node.isMap())
    {
        std::map<std::string, Polyglot::Node> wrappedMap;
        for (const auto& entry : node.asMap())
        {
            wrappedMap[entry.first] = wrapWithWait(entry.second, client, flushPending);
        }
        return Polyglot::Node(wrappedMap);
    }

    if (node.isArray())
    {
        std::vector<Polyglot::Node> wrappedArray;
        wrappedArray.reserve(node.asArray().size());
        for (const Polyglot::Node& item : node.asArray())
        {
            wrappedArray.push_back(wrapWithWait(item, client, flushPending));
        }
        return Polyglot::Node(wrappedArray);
    }

    return node;
}

void ScriptBridge::bind(Polyglot::Engine& engine, CadaverClient& client, std::function<bool()> isCanceled)
{
    auto                  pendingFutures = std::make_shared<std::vector<std::future<void>>>();
    std::function<void()> flushPending   = makeFlushPending(client, pendingFutures, isCanceled);

    std::function<Polyglot::Node(const Polyglot::Node&)> executeCallback = [&client, pendingFutures, isCanceled](const Polyglot::Node& input) -> Polyglot::Node
    {
        if (isCanceled && isCanceled())
        {
            throw std::runtime_error("Script execution canceled");
        }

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
        pendingFutures->push_back(client.getCommandQueue().enqueueTracked(input));
        return Polyglot::Node();
    };

    std::function<Polyglot::Node(const Polyglot::Node&)> readFileCallback = [isCanceled](const Polyglot::Node& input) -> Polyglot::Node
    {
        if (isCanceled && isCanceled())
        {
            throw std::runtime_error("Script execution canceled");
        }
        return Polyglot::Node(FileReader::readBytes(input.asString()));
    };

    std::unique_ptr<ProjectReadView> readView = client.getGatedDatabase().getReadView();

    std::map<std::string, Polyglot::Node> root;
    root["execute"]      = executeCallback;
    root["project"]      = wrapWithWait(readView->getProject().toAPI(), client, flushPending);
    root["workspace"]    = wrapWithWait(client.getWorkspace().toAPI(), client, flushPending);
    root["preferences"]  = wrapWithWait(client.getWorkspace().getPreferences().toAPI(), client, flushPending);
    root["selection"]    = wrapWithWait(client.getWorkspace().getSelection().toAPI(), client, flushPending);
    root["taskRegistry"] = wrapWithWait(client.getWorkspace().getTaskRegistry().toAPI(), client, flushPending);
    root["readFile"]     = readFileCallback;

    engine.setVar("cadaver", Polyglot::Node(root));
}

void ScriptBridge::execute(Polyglot::Engine& engine, CadaverClient& client, const std::string& script, std::function<bool()> isCanceled)
{
    auto                  pendingFutures = std::make_shared<std::vector<std::future<void>>>();
    std::function<void()> flushPending   = makeFlushPending(client, pendingFutures, isCanceled);

    std::function<Polyglot::Node(const Polyglot::Node&)> executeCallback = [&client, pendingFutures, isCanceled](const Polyglot::Node& input) -> Polyglot::Node
    {
        if (isCanceled && isCanceled())
        {
            throw std::runtime_error("Script execution canceled");
        }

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
        pendingFutures->push_back(client.getCommandQueue().enqueueTracked(input));
        return Polyglot::Node();
    };

    std::function<Polyglot::Node(const Polyglot::Node&)> readFileCallback = [isCanceled](const Polyglot::Node& input) -> Polyglot::Node
    {
        if (isCanceled && isCanceled())
        {
            throw std::runtime_error("Script execution canceled");
        }
        return Polyglot::Node(FileReader::readBytes(input.asString()));
    };

    std::map<std::string, Polyglot::Node> root;
    {
        std::unique_ptr<ProjectReadView> readView = client.getGatedDatabase().getReadView();
        root["execute"]                           = executeCallback;
        root["project"]                           = wrapWithWait(readView->getProject().toAPI(), client, flushPending);
        root["workspace"]                         = wrapWithWait(client.getWorkspace().toAPI(), client, flushPending);
        root["preferences"]                       = wrapWithWait(client.getWorkspace().getPreferences().toAPI(), client, flushPending);
        root["selection"]                         = wrapWithWait(client.getWorkspace().getSelection().toAPI(), client, flushPending);
        root["taskRegistry"]                      = wrapWithWait(client.getWorkspace().getTaskRegistry().toAPI(), client, flushPending);
        root["readFile"]                          = readFileCallback;
    }

    engine.setVar("cadaver", Polyglot::Node(root));
    engine.executeString(script);
    flushPending();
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

#include <atomic>
#include <chrono>
#include <thread>

TEST_CASE("ScriptBridge/AsyncThreadInterleavesExecuteAndReadLuaAndPython")
{
    CadaverClient     client;
    std::atomic<bool> workerDone{ false };
    std::string       workerError;

    std::thread worker(
      [&]()
      {
          try
          {
              ScriptBridge             bridge;
              Polyglot::Lua::LuaEngine luaEngine;
              bridge.execute(luaEngine,
                             client,
                             "cadaver.execute({type = \"GenerateCube\", version = 1, assetGuid = \"22222222-2222-4222-8222-222222222201\", assetName = \"AsyncLuaCube\"})\n"
                             "count = cadaver.project.getAssetCount()\n"
                             "assert(count == 1, \"Expected 1 asset after Lua execute\")");

              Polyglot::Python::PythonEngine pyEngine;
              bridge.execute(pyEngine,
                             client,
                             "cadaver[\"execute\"]({\"type\": \"GenerateCube\", \"version\": 1, \"assetGuid\": \"22222222-2222-4222-8222-222222222202\", \"assetName\": \"AsyncPyCube\"})\n"
                             "count = cadaver[\"project\"][\"getAssetCount\"]()\n"
                             "assert count == 2, f\"Expected 2 assets after Python execute, got {count}\"");
          }
          catch (const std::exception& e)
          {
              workerError = e.what();
          }
          workerDone.store(true);
      });

    while (!workerDone.load())
    {
        client.getDefer().process();
        client.getCommandQueue().process(client.getSequencer());
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    worker.join();

    INFO(workerError);
    CHECK(workerError.empty());
    CHECK(client.getGatedDatabase().getReadView()->getProject().getAssetCount() == 2u);
}
#endif
