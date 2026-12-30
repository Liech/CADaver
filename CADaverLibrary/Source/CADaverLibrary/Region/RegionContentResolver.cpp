#include "Region/RegionContentResolver.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Asset.h"
#include "Core/Database/Project.h"
#include "Region/Ports/ContentHost.h"

#include <algorithm>
#include <glm/gtc/matrix_inverse.hpp>
#include <set>

RegionContentResolver::RegionContentResolver() {}

RegionContentResolver::~RegionContentResolver() {}

std::vector<CADacomb::GUID> RegionContentResolver::getLinkedContentIds(const CADacomb::SceneGraph::SceneGraph& graph, const Asset& regionAsset)
{
    std::vector<CADacomb::GUID> result;
    const CADacomb::GUID&       regionId = regionAsset.getId();

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph.getConnections(regionId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link || conn->getParentNodeId() != regionId)
        {
            continue;
        }

        std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort  = regionAsset.getPort(conn->getParentPortId()).lock();
        const auto*                                       contentHost = dynamic_cast<const ContentHost*>(parentPort.get());
        if (!contentHost || !contentHost->isContentHost())
        {
            continue;
        }

        const CADacomb::GUID& childId = conn->getChildNodeId();
        if (std::find(result.begin(), result.end(), childId) == result.end())
        {
            result.push_back(childId);
        }
    }

    return result;
}

std::vector<CADacomb::GUID> RegionContentResolver::getHostRegionIds(const Project& project, const CADacomb::GUID& contentId)
{
    std::vector<CADacomb::GUID>                             result;
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return result;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(contentId))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link || conn->getChildNodeId() != contentId)
        {
            continue;
        }

        std::shared_ptr<const Asset> parentAsset = project.getAsset(conn->getParentNodeId());
        if (!parentAsset)
        {
            continue;
        }

        std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort  = parentAsset->getPort(conn->getParentPortId()).lock();
        const auto*                                       contentHost = dynamic_cast<const ContentHost*>(parentPort.get());
        if (!contentHost || !contentHost->isContentHost())
        {
            continue;
        }

        const CADacomb::GUID& parentId = parentAsset->getId();
        if (std::find(result.begin(), result.end(), parentId) == result.end())
        {
            result.push_back(parentId);
        }
    }

    return result;
}

glm::dmat4 RegionContentResolver::resolveContentWorldFrame(const Project& project, const CADacomb::GUID& contentId, const CADacomb::GUID& contextRegionId)
{
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return glm::dmat4(1.0);
    }

    std::vector<CADacomb::GUID> chain;
    std::set<CADacomb::GUID>    visited;
    CADacomb::GUID              currentId = contentId;
    while (!currentId.isEmpty() && visited.insert(currentId).second)
    {
        chain.push_back(currentId);
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> parentAttach = graph->getParentAttachment(currentId).lock();
        if (!parentAttach)
        {
            break;
        }
        currentId = parentAttach->getParentNodeId();
    }

    if (chain.empty() || chain.back() == project.getRootAssetId())
    {
        return glm::dmat4(1.0);
    }

    CADacomb::GUID targetRegionId = contextRegionId;
    if (targetRegionId.isEmpty())
    {
        for (const CADacomb::GUID& ancestorId : chain)
        {
            std::vector<CADacomb::GUID> hosts = getHostRegionIds(project, ancestorId);
            if (!hosts.empty())
            {
                targetRegionId = hosts.front();
                break;
            }
        }
    }

    if (targetRegionId.isEmpty())
    {
        return glm::dmat4(1.0);
    }

    std::shared_ptr<const Asset> regionAsset = project.getAsset(targetRegionId);
    if (!regionAsset)
    {
        return glm::dmat4(1.0);
    }

    std::vector<CADacomb::GUID> linkedIds = getLinkedContentIds(*graph, *regionAsset);
    for (const CADacomb::GUID& ancestorId : chain)
    {
        if (std::find(linkedIds.begin(), linkedIds.end(), ancestorId) != linkedIds.end())
        {
            std::shared_ptr<const Asset> linkedRoot = project.getAsset(ancestorId);
            if (linkedRoot)
            {
                return regionAsset->getWorldTransform() * glm::inverse(linkedRoot->getWorldTransform());
            }
        }
    }

    return regionAsset->getWorldTransform();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Region/BoxRegionAsset.h"
#include "Region/Ports/PlanarSourcePort.h"
#include "Region/Ports/VolumeSourcePort.h"
#include "Region/Rect/RectRegionAsset.h"
#include "Workspace/SceneGraph/NodeAsset.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("RegionContentResolver/LinkQueries")
{
    Project project;
    auto    graph = project.getSceneGraph().lock();

    auto box = std::make_shared<BoxRegionAsset>();
    project.addAsset(box);
    glm::dmat4 boxTf = glm::translate(glm::dmat4(1.0), glm::dvec3(4.0, 5.0, 6.0));
    REQUIRE(project.setAssetTransformation(box->getId(), boxTf));

    auto rect = std::make_shared<RectRegionAsset>();
    project.addAsset(rect);

    auto volNode = std::make_shared<NodeAsset>();
    volNode->addPort(std::make_shared<VolumeSourcePort>());
    project.addAsset(volNode);
    graph->disconnect(graph->getParentAttachment(volNode->getId()).lock()->getId());

    auto planarNode = std::make_shared<NodeAsset>();
    planarNode->addPort(std::make_shared<PlanarSourcePort>());
    project.addAsset(planarNode);
    graph->disconnect(graph->getParentAttachment(planarNode->getId()).lock()->getId());

    REQUIRE(project.linkResource(box->getId(), volNode->getId(), "Volume"));
    REQUIRE(project.linkResource(rect->getId(), planarNode->getId(), "Planar"));

    CHECK(RegionContentResolver::getLinkedContentIds(*graph, *volNode).empty());

    std::vector<CADacomb::GUID> boxContents = RegionContentResolver::getLinkedContentIds(*graph, *box);
    REQUIRE(boxContents.size() == 1);
    CHECK(boxContents[0] == volNode->getId());

    std::vector<CADacomb::GUID> rectContents = RegionContentResolver::getLinkedContentIds(*graph, *rect);
    REQUIRE(rectContents.size() == 1);
    CHECK(rectContents[0] == planarNode->getId());

    std::vector<CADacomb::GUID> hostRegions = RegionContentResolver::getHostRegionIds(project, volNode->getId());
    REQUIRE(hostRegions.size() == 1);
    CHECK(hostRegions[0] == box->getId());

    std::vector<CADacomb::GUID> rectHostRegions = RegionContentResolver::getHostRegionIds(project, planarNode->getId());
    REQUIRE(rectHostRegions.size() == 1);
    CHECK(rectHostRegions[0] == rect->getId());
}

TEST_CASE("RegionContentResolver/ResolveContentWorldFrame")
{
    Project project;
    auto    graph = project.getSceneGraph().lock();

    auto normalNode = std::make_shared<NodeAsset>();
    project.addAsset(normalNode);
    glm::dmat4 identityFrame = RegionContentResolver::resolveContentWorldFrame(project, normalNode->getId(), CADacomb::GUID());
    CHECK(identityFrame == glm::dmat4(1.0));

    auto boxA = std::make_shared<BoxRegionAsset>();
    project.addAsset(boxA);
    glm::dmat4 tfA = glm::translate(glm::dmat4(1.0), glm::dvec3(10.0, 0.0, 0.0)) * glm::rotate(glm::dmat4(1.0), glm::radians(90.0), glm::dvec3(0.0, 0.0, 1.0));
    REQUIRE(project.setAssetTransformation(boxA->getId(), tfA));

    auto boxB = std::make_shared<BoxRegionAsset>();
    project.addAsset(boxB);
    glm::dmat4 tfB = glm::translate(glm::dmat4(1.0), glm::dvec3(-5.0, 3.0, 2.0));
    REQUIRE(project.setAssetTransformation(boxB->getId(), tfB));

    auto rootSdf = std::make_shared<NodeAsset>();
    rootSdf->addPort(std::make_shared<VolumeSourcePort>());
    project.addAsset(rootSdf);
    graph->disconnect(graph->getParentAttachment(rootSdf->getId()).lock()->getId());
    REQUIRE(project.linkResource(boxA->getId(), rootSdf->getId(), "Volume"));

    auto subSdf = std::make_shared<NodeAsset>();
    subSdf->addPort(std::make_shared<VolumeSourcePort>());
    project.addAsset(subSdf);
    graph->disconnect(graph->getParentAttachment(subSdf->getId()).lock()->getId());

    CADacomb::SceneGraph::PortConnection csgAttach;
    csgAttach.setMode(CADacomb::SceneGraph::ConnectionMode::Attach);
    csgAttach.setParentNodeId(rootSdf->getId());
    csgAttach.setParentPortId(rootSdf->getPorts()[1]->getId());
    csgAttach.setChildNodeId(subSdf->getId());
    csgAttach.setChildPortId(subSdf->getPorts()[0]->getId());
    glm::dmat4 localSubOffset = glm::translate(glm::dmat4(1.0), glm::dvec3(0.0, 2.0, 0.0));
    csgAttach.setLocalOffset(localSubOffset);
    REQUIRE(graph->connect(csgAttach));

    glm::dmat4 rootFrame = RegionContentResolver::resolveContentWorldFrame(project, rootSdf->getId(), boxA->getId());
    CHECK(rootFrame[3].x == Catch::Approx(10.0));

    glm::dmat4 subInA      = RegionContentResolver::resolveContentWorldFrame(project, subSdf->getId(), boxA->getId());
    glm::dmat4 subWorldInA = subInA * subSdf->getWorldTransform();
    glm::dmat4 expectedInA = tfA * localSubOffset;
    CHECK(subWorldInA[3].x == Catch::Approx(expectedInA[3].x).margin(1e-6));
    CHECK(subWorldInA[3].y == Catch::Approx(expectedInA[3].y).margin(1e-6));
    CHECK(subWorldInA[3].z == Catch::Approx(expectedInA[3].z).margin(1e-6));

    REQUIRE(project.linkResource(boxB->getId(), subSdf->getId(), "Volume"));
    glm::dmat4 subInB      = RegionContentResolver::resolveContentWorldFrame(project, subSdf->getId(), boxB->getId());
    glm::dmat4 subWorldInB = subInB * subSdf->getWorldTransform();
    CHECK(subWorldInB[3].x == Catch::Approx(tfB[3].x).margin(1e-6));
    CHECK(subWorldInB[3].y == Catch::Approx(tfB[3].y).margin(1e-6));
    CHECK(subWorldInB[3].z == Catch::Approx(tfB[3].z).margin(1e-6));
}
#endif
