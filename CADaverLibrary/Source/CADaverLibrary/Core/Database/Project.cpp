#include "Core/Database/Project.h"

#include "CADacomb/Scene/Asset/RootAsset.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Resources/Texture/TextureResource.h"

Project::Project()
  : sceneGraph(std::make_shared<CADacomb::SceneGraph::SceneGraph>())
{
    clear();
}

Project::~Project() {}

void Project::addAsset(std::shared_ptr<Asset> asset)
{
    if (!asset)
    {
        return;
    }

    asset->setSceneGraph(sceneGraph);
    addBorrowedAsset(std::move(asset));
}

void Project::addBorrowedAsset(std::shared_ptr<Asset> asset)
{
    if (!asset)
    {
        return;
    }

    sceneGraph->getAssets().addAsset(asset);

    std::shared_ptr<const CADacomb::Scene::Asset> root = sceneGraph->getAssets().getAsset(rootAssetId).lock();
    if (!root || root->getPorts().empty())
    {
        return;
    }

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : asset->getPorts())
    {
        if (port->getType() == "Base" && port->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            CADacomb::SceneGraph::PortConnection connection;
            connection.setParentNodeId(root->getId());
            connection.setParentPortId(root->getPorts()[0]->getId());
            connection.setChildNodeId(asset->getId());
            connection.setChildPortId(port->getId());
            sceneGraph->connect(connection);
            break;
        }
    }
}

void Project::removeAsset(const CADacomb::GUID& guid)
{
    sceneGraph->disconnectOwner(guid);
    sceneGraph->getAssets().removeAsset(guid);
}

void Project::clear()
{
    sceneGraph->clear();
    sceneGraph->getAssets().clear();

    auto root = std::make_shared<CADacomb::Scene::RootAsset>();
    root->setSceneGraph(sceneGraph);
    rootAssetId = root->getId();
    sceneGraph->getAssets().addAsset(root);
}

bool Project::setAssetTransformation(const CADacomb::GUID& guid, const glm::dmat4& transformation)
{
    std::shared_ptr<Asset> asset = getAsset(guid);
    if (!asset)
    {
        return false;
    }

    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentAttachment = sceneGraph->getParentAttachment(guid).lock();
    if (!parentAttachment)
    {
        return false;
    }

    if (!sceneGraph->updateConnectionLocalOffset(parentAttachment->getId(), transformation))
    {
        return false;
    }

    return true;
}

bool Project::linkResource(const CADacomb::GUID& parentAssetId, const CADacomb::GUID& childAssetId, const std::string& portType)
{
    std::shared_ptr<const CADacomb::Scene::Asset> parentAsset = sceneGraph->getAssets().getAsset(parentAssetId).lock();
    std::shared_ptr<const CADacomb::Scene::Asset> childAsset  = sceneGraph->getAssets().getAsset(childAssetId).lock();
    if (!parentAsset || !childAsset)
    {
        return false;
    }

    std::shared_ptr<CADacomb::SceneGraph::Port> parentPort;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : parentAsset->getPorts())
    {
        if (port->getType() == portType && port->getGender() == CADacomb::SceneGraph::PortGender::Female)
        {
            parentPort = port;
            break;
        }
    }

    std::shared_ptr<CADacomb::SceneGraph::Port> childPort;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : childAsset->getPorts())
    {
        if (port->getType() == portType && port->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            childPort = port;
            break;
        }
    }

    if (!parentPort || !childPort)
    {
        return false;
    }

    if (parentPort->getMaxLinks() == 1)
    {
        for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : sceneGraph->getConnections(parentAssetId, parentPort->getId()))
        {
            std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = weakConn.lock();
            if (existing && existing->getMode() == CADacomb::SceneGraph::ConnectionMode::Link)
            {
                sceneGraph->disconnect(existing->getId());
            }
        }
    }

    CADacomb::SceneGraph::PortConnection link;
    link.setMode(CADacomb::SceneGraph::ConnectionMode::Link);
    link.setParentNodeId(parentAssetId);
    link.setParentPortId(parentPort->getId());
    link.setChildNodeId(childAssetId);
    link.setChildPortId(childPort->getId());
    return sceneGraph->connect(link);
}

std::shared_ptr<const Asset> Project::getLinkedAsset(const CADacomb::GUID& parentAssetId, const std::string& portType) const
{
    std::shared_ptr<const CADacomb::Scene::Asset> parentAsset = sceneGraph->getAssets().getAsset(parentAssetId).lock();
    if (!parentAsset)
    {
        return nullptr;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : sceneGraph->getConnections(parentAssetId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getParentNodeId() == parentAssetId)
        {
            std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = parentAsset->getPort(conn->getParentPortId()).lock();
            if (parentPort && parentPort->getType() == portType)
            {
                return getAsset(conn->getChildNodeId());
            }
        }
    }
    return nullptr;
}

std::shared_ptr<Asset> Project::getLinkedAsset(const CADacomb::GUID& parentAssetId, const std::string& portType)
{
    std::shared_ptr<const CADacomb::Scene::Asset> parentAsset = sceneGraph->getAssets().getAsset(parentAssetId).lock();
    if (!parentAsset)
    {
        return nullptr;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : sceneGraph->getConnections(parentAssetId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getParentNodeId() == parentAssetId)
        {
            std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = parentAsset->getPort(conn->getParentPortId()).lock();
            if (parentPort && parentPort->getType() == portType)
            {
                return getAsset(conn->getChildNodeId());
            }
        }
    }
    return nullptr;
}

std::vector<std::shared_ptr<const Asset>> Project::getLinkedAssets(const CADacomb::GUID& parentAssetId, const std::string& portType) const
{
    std::vector<std::shared_ptr<const Asset>>     result;
    std::shared_ptr<const CADacomb::Scene::Asset> parentAsset = sceneGraph->getAssets().getAsset(parentAssetId).lock();
    if (!parentAsset)
    {
        return result;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : sceneGraph->getConnections(parentAssetId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getParentNodeId() == parentAssetId)
        {
            std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = parentAsset->getPort(conn->getParentPortId()).lock();
            if (parentPort && parentPort->getType() == portType)
            {
                std::shared_ptr<const Asset> child = getAsset(conn->getChildNodeId());
                if (child)
                {
                    result.push_back(child);
                }
            }
        }
    }
    return result;
}

bool Project::linkTexture(const CADacomb::GUID& textureResourceId, const CADacomb::GUID& targetAssetId)
{
    return linkResource(targetAssetId, textureResourceId, "Texture");
}

std::shared_ptr<const TextureResource> Project::getLinkedTexture(const CADacomb::GUID& targetAssetId) const
{
    return std::dynamic_pointer_cast<const TextureResource>(getLinkedAsset(targetAssetId, "Texture"));
}

size_t Project::getAssetCount() const
{
    return getAssets().size();
}

bool Project::hasAsset(const CADacomb::GUID& guid) const
{
    return getAsset(guid) != nullptr;
}

std::shared_ptr<const Asset> Project::getAsset(const CADacomb::GUID& guid) const
{
    return std::dynamic_pointer_cast<const Asset>(sceneGraph->getAssets().getAsset(guid).lock());
}

std::shared_ptr<Asset> Project::getAsset(const CADacomb::GUID& guid)
{
    return std::dynamic_pointer_cast<Asset>(sceneGraph->getAssets().getAsset(guid).lock());
}

std::vector<std::shared_ptr<const Asset>> Project::getAssets() const
{
    const std::vector<std::shared_ptr<CADacomb::Scene::Asset>>& registryAssets = sceneGraph->getAssets().getAssets();
    std::vector<std::shared_ptr<const Asset>>                   result;
    result.reserve(registryAssets.size());
    for (const std::shared_ptr<CADacomb::Scene::Asset>& entry : registryAssets)
    {
        std::shared_ptr<const Asset> typed = std::dynamic_pointer_cast<const Asset>(entry);
        if (typed)
        {
            result.push_back(typed);
        }
    }
    return result;
}

std::vector<std::shared_ptr<Asset>> Project::getAssets()
{
    const std::vector<std::shared_ptr<CADacomb::Scene::Asset>>& registryAssets = sceneGraph->getAssets().getAssets();
    std::vector<std::shared_ptr<Asset>>                         result;
    result.reserve(registryAssets.size());
    for (const std::shared_ptr<CADacomb::Scene::Asset>& entry : registryAssets)
    {
        std::shared_ptr<Asset> typed = std::dynamic_pointer_cast<Asset>(entry);
        if (typed)
        {
            result.push_back(typed);
        }
    }
    return result;
}

CADacomb::Scene::AssetRegistry& Project::getAssetRegistry()
{
    return sceneGraph->getAssets();
}

const CADacomb::Scene::AssetRegistry& Project::getAssetRegistry() const
{
    return sceneGraph->getAssets();
}

std::weak_ptr<CADacomb::SceneGraph::SceneGraph> Project::getSceneGraph()
{
    return sceneGraph;
}

std::weak_ptr<const CADacomb::SceneGraph::SceneGraph> Project::getSceneGraph() const
{
    return sceneGraph;
}

const CADacomb::GUID& Project::getRootAssetId() const
{
    return rootAssetId;
}

void Project::setRootAssetId(const CADacomb::GUID& id)
{
    rootAssetId = id;
}

void Project::bindSceneGraphToAssets()
{
    for (const std::shared_ptr<CADacomb::Scene::Asset>& entry : sceneGraph->getAssets().getAssets())
    {
        if (entry)
        {
            entry->setSceneGraph(sceneGraph);
        }
    }
}

#ifdef ISTESTPROJECT
#include "Geometry/Triangulation/TriangulationAsset.h"
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("Project/AddAndGetAssetByGuid")
{
    Project project;
    CHECK(project.getAssetCount() == 0);

    auto asset = std::make_shared<TriangulationAsset>();
    asset->setName("Cube");
    CADacomb::GUID guid = asset->getId();
    CHECK_FALSE(guid.isEmpty());

    project.addAsset(asset);
    CHECK(project.getAssetCount() == 1);
    CHECK(project.hasAsset(guid));
    CHECK(project.getAsset(guid) == asset);
}

TEST_CASE("Project/RemoveAssetByGuid")
{
    Project project;
    auto    asset1 = std::make_shared<TriangulationAsset>();
    asset1->setName("A");
    auto asset2 = std::make_shared<TriangulationAsset>();
    asset2->setName("B");

    project.addAsset(asset1);
    project.addAsset(asset2);
    CHECK(project.getAssetCount() == 2);

    project.removeAsset(asset2->getId());
    CHECK(project.getAssetCount() == 1);
    CHECK_FALSE(project.hasAsset(asset2->getId()));

    project.clear();
    CHECK(project.getAssetCount() == 0);
}

TEST_CASE("Project/SceneGraphConnectionAndSetAssetTransformation")
{
    Project project;
    auto    asset = std::make_shared<TriangulationAsset>();

    project.addAsset(asset);

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    REQUIRE(graph != nullptr);
    CHECK_FALSE(asset->getPorts().empty());
    CHECK_FALSE(graph->getParentAttachment(asset->getId()).expired());
    CHECK(asset->getWorldTransform() == glm::dmat4(1.0));

    size_t     revBefore        = asset->getRevision();
    glm::dmat4 updatedTransform = glm::translate(glm::dmat4(1.0), glm::dvec3(7.0, 8.0, 9.0));
    CHECK(project.setAssetTransformation(asset->getId(), updatedTransform));
    CHECK(asset->getWorldTransform() == updatedTransform);
    CHECK(asset->getRevision() == revBefore);

    project.clear();
    CHECK(project.getAssetCount() == 0);
    CHECK(project.getSceneGraph().lock()->getAssets().getAssets().size() == 1);
}
#endif
