#include "Windows/Windows.h"

#include "CADaverClient/CadaverClient.h"
#include "CADaverClient/Execution/CommandSequencer.h"
#include "CADaverClient/Execution/Defer.h"
#include "CADaverClient/Execution/FrameCommandQueue.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Windows/Window.h"
#include "Windows/WindowFactory.h"

#include <imgui.h>
#include <vector>

Windows::Windows() {}

Windows::~Windows() {}

void Windows::setInput(GatedDatabase& gatedDatabaseInput, Defer& deferInput)
{
    gatedDatabase = &gatedDatabaseInput;
    defer         = &deferInput;

    for (auto& pair : windowMap)
    {
        if (pair.second)
        {
            pair.second->setInput(*gatedDatabase, *defer, *this);
        }
    }
}

void Windows::setClient(CadaverClient& clientInput)
{
    client = &clientInput;
}

void Windows::setCommandQueue(FrameCommandQueue& commandQueueInput)
{
    commandQueue = &commandQueueInput;
}

void Windows::setWorkspace(Workspace& workspaceInput)
{
    workspace = &workspaceInput;
}

void Windows::setMoveAssetHandler(const std::function<void(const CADacomb::GUID&, const CADacomb::GUID&)>& handler)
{
    moveAssetHandler = handler;
}

bool Windows::canMoveAsset() const
{
    return static_cast<bool>(moveAssetHandler);
}

void Windows::requestMoveAsset(const CADacomb::GUID& assetGuid, const CADacomb::GUID& contextRegionGuid) const
{
    if (moveAssetHandler)
    {
        moveAssetHandler(assetGuid, contextRegionGuid);
    }
}

void Windows::open(const std::string& type)
{
    auto it = windowMap.find(type);
    if (it == windowMap.end() || !it->second)
    {
        WindowFactory factory;
        auto          created = factory.create(type);
        if (!created)
        {
            return;
        }
        if (gatedDatabase && defer)
        {
            created->setInput(*gatedDatabase, *defer, *this);
        }
        windowMap[type] = created;
        it              = windowMap.find(type);
    }

    it->second->open();
}

void Windows::remove(const std::string& type)
{
    auto it = windowMap.find(type);
    if (it != windowMap.end())
    {
        if (it->second)
        {
            it->second->close();
        }
        windowMap.erase(it);
    }
}

std::shared_ptr<Window> Windows::get(const std::string& type) const
{
    auto it = windowMap.find(type);
    if (it != windowMap.end())
    {
        return it->second;
    }
    return nullptr;
}

void Windows::render()
{
    std::unique_ptr<ProjectReadView> frameReadView = gatedDatabase ? gatedDatabase->getReadView() : nullptr;
    activeReadView                                 = frameReadView.get();

    std::vector<std::string> keys;
    keys.reserve(windowMap.size());
    for (const auto& pair : windowMap)
    {
        keys.push_back(pair.first);
    }

    std::vector<std::string> closedTypes;

    for (const auto& key : keys)
    {
        auto it = windowMap.find(key);
        if (it == windowMap.end() || !it->second)
        {
            closedTypes.push_back(key);
            continue;
        }

        if (gatedDatabase && defer)
        {
            it->second->setInput(*gatedDatabase, *defer, *this);
        }

        if (it->second->consumeFocus())
        {
            ImGui::SetNextWindowFocus();
        }

        it->second->render();

        if (!it->second->isOpen())
        {
            closedTypes.push_back(key);
        }
    }

    for (const auto& type : closedTypes)
    {
        windowMap.erase(type);
    }

    activeReadView = nullptr;
}

const ProjectReadView* Windows::getReadView() const
{
    return activeReadView;
}

CadaverClient* Windows::getClient() const
{
    return client;
}

CommandSequencer* Windows::getSequencer() const
{
    return client ? &client->getSequencer() : nullptr;
}

FrameCommandQueue* Windows::getCommandQueue() const
{
    return commandQueue;
}

Workspace* Windows::getWorkspace() const
{
    return workspace;
}

void Windows::enqueue(const Polyglot::Node& command) const
{
    commandQueue->enqueue(command);
}

std::future<void> Windows::executeAsync(const Polyglot::Node& command) const
{
    if (CommandSequencer* sequencer = getSequencer())
    {
        return sequencer->executeAsync(command);
    }
    return gatedDatabase->executeAsync(command);
}

std::set<std::string> Windows::getOpen() const
{
    std::set<std::string> openTypes;
    for (const auto& pair : windowMap)
    {
        if (pair.second && pair.second->isOpen())
        {
            openTypes.insert(pair.first);
        }
    }
    return openTypes;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Windows/OpenAndRemove")
{
    Windows container;
    CHECK(container.getOpen().empty());
    CHECK(container.get("LandscapeGenerator") == nullptr);

    container.open("LandscapeGenerator");
    CHECK(container.getOpen().count("LandscapeGenerator") == 1);
    REQUIRE(container.get("LandscapeGenerator") != nullptr);
    CHECK(container.get("LandscapeGenerator")->isOpen());

    container.remove("LandscapeGenerator");
    CHECK(container.getOpen().empty());
    CHECK(container.get("LandscapeGenerator") == nullptr);
}
#endif
