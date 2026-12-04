#include "Database/Project.h"

#include "CADacomb/Scene/SceneGraph/Port/MatrixPort.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "Database/Asset/TextureResource.h"

Project::Project() {}

Project::~Project() {}

void Project::addAsset(std::shared_ptr<Asset> asset)
{
    if (!asset)
    {
        return;
    }

    assetRegistry.addAsset(asset);

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = assetRegistry.getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  root  = graph->getRootNode().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  node  = asset->getSceneNode().lock();

    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : node->getPorts())
    {
        if (port->getType() == "Base" && port->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            CADacomb::SceneGraph::PortConnection connection;
            connection.setParentNodeId(root->getId());
            connection.setParentPortId(root->getPorts()[0]->getId());
            connection.setParentParameters(CADacomb::SceneGraph::MatrixPort::toParameters(glm::dmat4(1.0)));
            connection.setChildNodeId(asset->getId());
            connection.setChildPortId(port->getId());
            assetRegistry.connect(connection);
            break;
        }
    }
}

void Project::removeAsset(const CADacomb::GUID& guid)
{
    assetRegistry.removeAsset(guid);
}

void Project::clear()
{
    assetRegistry = CADacomb::Scene::AssetRegistry();
}

bool Project::setAssetTransformation(const CADacomb::GUID& guid, const glm::dmat4& transformation)
{
    std::shared_ptr<Asset> asset = getAsset(guid);
    if (!asset)
    {
        return false;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph>     graph            = assetRegistry.getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentAttachment = graph->getParentAttachment(guid).lock();
    if (!parentAttachment)
    {
        return false;
    }

    if (!assetRegistry.updateConnectionParameters(parentAttachment->getId(), CADacomb::SceneGraph::MatrixPort::toParameters(transformation), {}))
    {
        return false;
    }

    asset->markModified();
    return true;
}

bool Project::linkTexture(const CADacomb::GUID& textureResourceId, const CADacomb::GUID& targetAssetId)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph      = assetRegistry.getSceneGraph().lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  sourceNode = graph->getNode(textureResourceId).lock();
    std::shared_ptr<const CADacomb::SceneGraph::SceneNode>  targetNode = graph->getNode(targetAssetId).lock();
    if (!sourceNode || !targetNode)
    {
        return false;
    }

    CADacomb::GUID sourcePortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : sourceNode->getPorts())
    {
        if (port->getType() == "Texture" && port->getGender() == CADacomb::SceneGraph::PortGender::Male)
        {
            sourcePortId = port->getId();
            break;
        }
    }

    CADacomb::GUID targetPortId;
    for (const std::shared_ptr<CADacomb::SceneGraph::Port>& port : targetNode->getPorts())
    {
        if (port->getType() == "Texture" && port->getGender() == CADacomb::SceneGraph::PortGender::Female)
        {
            targetPortId = port->getId();
            break;
        }
    }

    if (sourcePortId.isEmpty() || targetPortId.isEmpty())
    {
        return false;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(targetAssetId, targetPortId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> existing = weakConn.lock();
        if (existing && existing->getMode() == CADacomb::SceneGraph::ConnectionMode::Link)
        {
            assetRegistry.disconnect(existing->getId());
        }
    }

    CADacomb::SceneGraph::PortConnection link;
    link.setMode(CADacomb::SceneGraph::ConnectionMode::Link);
    link.setParentNodeId(targetAssetId);
    link.setParentPortId(targetPortId);
    link.setChildNodeId(textureResourceId);
    link.setChildPortId(sourcePortId);
    return assetRegistry.connect(link);
}

std::shared_ptr<const TextureResource> Project::getLinkedTexture(const CADacomb::GUID& targetAssetId) const
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = assetRegistry.getSceneGraph().lock();
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(targetAssetId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (conn && conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Link && conn->getParentNodeId() == targetAssetId)
        {
            std::shared_ptr<const TextureResource> resource = std::dynamic_pointer_cast<const TextureResource>(getAsset(conn->getChildNodeId()));
            if (resource)
            {
                return resource;
            }
        }
    }
    return nullptr;
}

size_t Project::getAssetCount() const
{
    return assetRegistry.getAssets().size();
}

bool Project::hasAsset(const CADacomb::GUID& guid) const
{
    return getAsset(guid) != nullptr;
}

std::shared_ptr<const Asset> Project::getAsset(const CADacomb::GUID& guid) const
{
    return std::dynamic_pointer_cast<const Asset>(assetRegistry.getAsset(guid).lock());
}

std::shared_ptr<Asset> Project::getAsset(const CADacomb::GUID& guid)
{
    return std::dynamic_pointer_cast<Asset>(assetRegistry.getAsset(guid).lock());
}

std::vector<std::shared_ptr<const Asset>> Project::getAssets() const
{
    const std::vector<std::shared_ptr<CADacomb::Scene::Asset>>& registryAssets = assetRegistry.getAssets();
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
    const std::vector<std::shared_ptr<CADacomb::Scene::Asset>>& registryAssets = assetRegistry.getAssets();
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
    return assetRegistry;
}

const CADacomb::Scene::AssetRegistry& Project::getAssetRegistry() const
{
    return assetRegistry;
}

std::weak_ptr<const CADacomb::SceneGraph::SceneGraph> Project::getSceneGraph() const
{
    return assetRegistry.getSceneGraph();
}

#ifdef ISTESTPROJECT
#include "Database/Asset/TriangulationAsset.h"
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
    CHECK_FALSE(asset->getSceneNode().expired());
    CHECK_FALSE(graph->getParentAttachment(asset->getId()).expired());
    CHECK(asset->getWorldTransform() == glm::dmat4(1.0));

    size_t     revBefore        = asset->getRevision();
    glm::dmat4 updatedTransform = glm::translate(glm::dmat4(1.0), glm::dvec3(7.0, 8.0, 9.0));
    CHECK(project.setAssetTransformation(asset->getId(), updatedTransform));
    CHECK(asset->getWorldTransform() == updatedTransform);
    CHECK(asset->getRevision() == revBefore + 1);

    project.clear();
    CHECK(project.getAssetCount() == 0);
    CHECK(project.getSceneGraph().lock()->getNodes().size() == 1);
}
#endif
