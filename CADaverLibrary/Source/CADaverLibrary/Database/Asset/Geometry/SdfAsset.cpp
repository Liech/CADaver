#include "Database/Asset/Geometry/SdfAsset.h"

#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Scene/SceneGraph/SceneNode.h"
#include "Database/Asset/GradientAsset.h"
#include "Database/Asset/Number/ConstantNumberAsset.h"
#include "Database/Asset/Number/TimeNumberAsset.h"
#include "Database/Port/Gradient/GradientTargetPort.h"
#include "Database/Port/Number/NumberTargetPort.h"
#include "Database/Project.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

SdfAsset::SdfAsset() {}

SdfAsset::~SdfAsset() {}

std::string SdfAsset::getType() const
{
    return "Sdf";
}

std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> SdfAsset::createPorts() const
{
    std::vector<std::unique_ptr<CADacomb::SceneGraph::Port>> ports = Asset::createPorts();
    ports.push_back(std::make_unique<NumberTargetPort>());
    ports.push_back(std::make_unique<GradientTargetPort>());
    return ports;
}

size_t SdfAsset::getSizeInBytes() const
{
    const CADacomb::Formula& formula = sdf.getFormula();
    return sizeof(SdfAsset) + formula.getName().size() + formula.getExpression().size() + formula.getHelper().size();
}

const CADacomb::Sdf& SdfAsset::getSdf() const
{
    return sdf;
}

void SdfAsset::setSdf(const CADacomb::Sdf& newSdf)
{
    sdf = newSdf;
    markModified();
}

const CADacomb::Formula& SdfAsset::getFormula() const
{
    return sdf.getFormula();
}

void SdfAsset::setFormula(const CADacomb::Formula& newFormula)
{
    sdf.setFormula(newFormula);
    markModified();
}

const CADacomb::AABB3& SdfAsset::getAABB() const
{
    return sdf.getAABB();
}

void SdfAsset::setAABB(const CADacomb::AABB3& newAabb)
{
    sdf.setAABB(newAabb);
    markModified();
}

CADacomb::FormulaBindings SdfAsset::resolveBindings(const Project& project, double currentTime) const
{
    CADacomb::FormulaBindings bindings;

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return bindings;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneNode> myNode = graph->getNode(getId()).lock();
    if (!myNode)
    {
        return bindings;
    }

    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> numberSources;
    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> gradientSources;

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
        {
            continue;
        }

        CADacomb::GUID myPortId;
        CADacomb::GUID otherNodeId;
        if (conn->getChildNodeId() == getId())
        {
            myPortId    = conn->getChildPortId();
            otherNodeId = conn->getParentNodeId();
        }
        else if (conn->getParentNodeId() == getId())
        {
            myPortId    = conn->getParentPortId();
            otherNodeId = conn->getChildNodeId();
        }
        else
        {
            continue;
        }

        std::shared_ptr<const CADacomb::SceneGraph::Port> myPort = myNode->getPort(myPortId).lock();
        if (!myPort)
        {
            continue;
        }

        std::shared_ptr<const Asset> otherAsset = project.getAsset(otherNodeId);
        if (!otherAsset)
        {
            continue;
        }

        if (myPort->getType() == "Number")
        {
            numberSources.emplace_back(otherAsset->getId().toString(), otherAsset);
        }
        else if (myPort->getType() == "Gradient")
        {
            gradientSources.emplace_back(otherAsset->getId().toString(), otherAsset);
        }
    }

    auto sortByGuid = [](const auto& a, const auto& b) { return a.first < b.first; };
    std::sort(numberSources.begin(), numberSources.end(), sortByGuid);
    std::sort(gradientSources.begin(), gradientSources.end(), sortByGuid);

    for (const auto& entry : numberSources)
    {
        if (auto constNum = std::dynamic_pointer_cast<const ConstantNumberAsset>(entry.second))
        {
            bindings.addNumber(constNum->getName(), constNum->getValue());
        }
        else if (auto timeNum = std::dynamic_pointer_cast<const TimeNumberAsset>(entry.second))
        {
            bindings.addNumber(timeNum->getName(), currentTime);
        }
    }

    for (const auto& entry : gradientSources)
    {
        if (auto grad = std::dynamic_pointer_cast<const GradientAsset>(entry.second))
        {
            bindings.addGradient(grad->getName(), grad->getGradient());
        }
    }

    return bindings;
}

std::vector<CADacomb::GUID> SdfAsset::getLinkedInputAssetIds(const Project& project) const
{
    std::vector<CADacomb::GUID>                             linkedIds;
    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return linkedIds;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneNode> myNode = graph->getNode(getId()).lock();
    if (!myNode)
    {
        return linkedIds;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
        {
            continue;
        }

        CADacomb::GUID myPortId;
        CADacomb::GUID otherNodeId;
        if (conn->getChildNodeId() == getId())
        {
            myPortId    = conn->getChildPortId();
            otherNodeId = conn->getParentNodeId();
        }
        else if (conn->getParentNodeId() == getId())
        {
            myPortId    = conn->getParentPortId();
            otherNodeId = conn->getChildNodeId();
        }
        else
        {
            continue;
        }

        std::shared_ptr<const CADacomb::SceneGraph::Port> myPort = myNode->getPort(myPortId).lock();
        if (myPort && (myPort->getType() == "Number" || myPort->getType() == "Gradient"))
        {
            linkedIds.push_back(otherNodeId);
        }
    }

    return linkedIds;
}

nlohmann::json SdfAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json         json   = Asset::toJson(resourceStore);
    const CADacomb::AABB3& bounds = sdf.getAABB();

    json["AssetData"] = {
        {   "Version",                                                           1 },
        {   "Formula",                                   sdf.getFormula().toJson() },
        { "BoundsMin", { bounds.getMin().x, bounds.getMin().y, bounds.getMin().z } },
        { "BoundsMax", { bounds.getMax().x, bounds.getMax().y, bounds.getMax().z } }
    };
    return json;
}

void SdfAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported SdfAsset version");
    }

    sdf.setFormula(CADacomb::Formula::fromJson(assetData.at("Formula")));

    const nlohmann::json& minJson = assetData.at("BoundsMin");
    const nlohmann::json& maxJson = assetData.at("BoundsMax");
    sdf.setAABB(CADacomb::AABB3(glm::dvec3(minJson.at(0).get<double>(), minJson.at(1).get<double>(), minJson.at(2).get<double>()),
                                glm::dvec3(maxJson.at(0).get<double>(), maxJson.at(1).get<double>(), maxJson.at(2).get<double>())));

    markModified();
}

#ifdef ISTESTPROJECT
#include "CADacomb/Binary/Storage/MemoryResourceStore.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("SdfAsset/DefaultStateAndModificationRevision")
{
    SdfAsset asset;
    CHECK(asset.getType() == "Sdf");
    CHECK(asset.getSizeInBytes() >= sizeof(SdfAsset));
    CHECK(asset.getFormula().getInputCount() == 3);
    CHECK(asset.getFormula().getOutputCount() == 1);

    size_t            rev0 = asset.getRevision();
    CADacomb::Formula f;
    f.setName("boxSdf");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - 0.25;");
    asset.setFormula(f);
    CHECK(asset.getRevision() > rev0);

    size_t rev1 = asset.getRevision();
    asset.setAABB(CADacomb::AABB3(glm::dvec3(-2.0), glm::dvec3(2.0)));
    CHECK(asset.getRevision() > rev1);
}

TEST_CASE("SdfAsset/JsonRoundTrip")
{
    SdfAsset original;
    original.setName("TorusField");

    CADacomb::Formula f;
    f.setName("sphereSdf");
    f.setInputCount(3);
    f.setOutputCount(1);
    f.setHelper("float radius() { return 0.5; }");
    f.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - radius();");
    original.setFormula(f);
    original.setAABB(CADacomb::AABB3(glm::dvec3(-2.5, -1.5, -3.5), glm::dvec3(2.5, 1.5, 3.5)));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);

    SdfAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "TorusField");
    CHECK(restored.getFormula().getName() == "sphereSdf");
    CHECK(restored.getFormula().getHelper() == "float radius() { return 0.5; }");
    CHECK(restored.getFormula().getExpression() == f.getExpression());
    CHECK(restored.getAABB().getMin().x == Catch::Approx(-2.5));
    CHECK(restored.getAABB().getMax().z == Catch::Approx(3.5));
}
#endif
