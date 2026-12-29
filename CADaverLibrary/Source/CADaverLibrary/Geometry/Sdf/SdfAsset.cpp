#include "Geometry/Sdf/SdfAsset.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Math/Formula/Formula.h"
#include "CADacomb/Scene/SceneGraph/ConnectionMode.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "CADacomb/Scene/SceneGraph/Port/Port.h"
#include "CADacomb/Scene/SceneGraph/PortConnection.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/Project.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/Ports/SdfAddPort.h"
#include "Geometry/Sdf/Ports/SdfIntersectPort.h"
#include "Geometry/Sdf/Ports/SdfSourcePort.h"
#include "Geometry/Sdf/Ports/SdfSubtractPort.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Resources/Gradient/GradientTargetPort.h"
#include "Resources/Material/MaterialTargetPort.h"
#include "Resources/Number/ConstantNumberAsset.h"
#include "Resources/Number/NumberTargetPort.h"
#include "Resources/Number/TimeNumberAsset.h"
#include <functional>
#include <map>

#include <algorithm>
#include <cassert>
#include <glm/gtc/matrix_inverse.hpp>
#include <stdexcept>
#include <utility>

SdfAsset::SdfAsset()
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    addPort(std::make_unique<MaterialTargetPort>());
    addPort(std::make_unique<SdfSourcePort>());
    addPort(std::make_unique<SdfAddPort>());
    addPort(std::make_unique<SdfSubtractPort>());
    addPort(std::make_unique<SdfIntersectPort>());
    addPort(std::make_unique<NumberTargetPort>());
    addPort(std::make_unique<GradientTargetPort>());
}

SdfAsset::~SdfAsset() {}

std::string SdfAsset::getType() const
{
    return "Sdf";
}

std::string SdfAsset::getDescription() const
{
    return "Asset: Sdf\nPurpose: Signed distance field defined by a formula. Wraps a signed distance function with optional linked Number and Gradient uniform ports. Can be converted to meshes (STL) "
           "or voxels (SVO).";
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

double SdfAsset::getSmoothness() const
{
    return sdf.getSmoothness();
}

void SdfAsset::setSmoothness(double newSmoothness)
{
    sdf.setSmoothness(newSmoothness);
    markModified();
}

CADacomb::Sdf SdfAsset::resolveSdf(const Project& project, double currentTime) const
{
    std::unordered_set<std::string> visited;
    CADacomb::Sdf                   resolved = resolveSdfInternal(project, currentTime, visited);
    resolved.setAABB(resolveCombinedAABB(project));
    return resolved;
}

CADacomb::Sdf SdfAsset::resolveSdfInternal(const Project& project, double currentTime, std::unordered_set<std::string>& visited) const
{
    CADacomb::Sdf resolved(sdf.getFormula(), sdf.getAABB());
    std::string   myIdStr = getId().toString();
    if (!visited.insert(myIdStr).second)
    {
        return resolved;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        visited.erase(myIdStr);
        return resolved;
    }

    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> numberSources;
    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> gradientSources;
    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> addSdfChildren;
    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> subtractSdfChildren;
    std::vector<std::pair<std::string, std::shared_ptr<const Asset>>> intersectSdfChildren;

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn)
        {
            continue;
        }

        if (conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
        {
            if (conn->getParentNodeId() == getId())
            {
                std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = getPort(conn->getParentPortId()).lock();
                if (parentPort && parentPort->getType() == "Sdf")
                {
                    std::shared_ptr<const Asset> childAsset = project.getAsset(conn->getChildNodeId());
                    if (childAsset && (std::dynamic_pointer_cast<const SdfAsset>(childAsset) || std::dynamic_pointer_cast<const CurveSdfAsset>(childAsset)))
                    {
                        if (parentPort->getClassName() == "SdfSubtractPort")
                        {
                            subtractSdfChildren.emplace_back(childAsset->getId().toString(), childAsset);
                        }
                        else if (parentPort->getClassName() == "SdfIntersectPort")
                        {
                            intersectSdfChildren.emplace_back(childAsset->getId().toString(), childAsset);
                        }
                        else
                        {
                            addSdfChildren.emplace_back(childAsset->getId().toString(), childAsset);
                        }
                    }
                }
            }
            continue;
        }

        if (conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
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

        std::shared_ptr<const CADacomb::SceneGraph::Port> myPort = getPort(myPortId).lock();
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
    std::sort(addSdfChildren.begin(), addSdfChildren.end(), sortByGuid);
    std::sort(subtractSdfChildren.begin(), subtractSdfChildren.end(), sortByGuid);
    std::sort(intersectSdfChildren.begin(), intersectSdfChildren.end(), sortByGuid);

    for (const auto& entry : numberSources)
    {
        if (auto constNum = std::dynamic_pointer_cast<const ConstantNumberAsset>(entry.second))
        {
            resolved.addNumber(constNum->getName(), constNum->getValue());
        }
        else if (auto timeNum = std::dynamic_pointer_cast<const TimeNumberAsset>(entry.second))
        {
            resolved.addNumber(timeNum->getName(), currentTime);
        }
    }

    for (const auto& entry : gradientSources)
    {
        if (auto grad = std::dynamic_pointer_cast<const GradientAsset>(entry.second))
        {
            resolved.addGradient(grad->getName(), grad->getGradient());
        }
    }

    glm::dmat4 myWorld        = getWorldTransform();
    auto       resolveChildFn = [&](const std::shared_ptr<const Asset>& childAsset, CADacomb::Sdf& outChildSdf) -> bool
    {
        if (visited.count(childAsset->getId().toString()) > 0)
        {
            return false;
        }
        if (auto childSdf = std::dynamic_pointer_cast<const SdfAsset>(childAsset))
        {
            outChildSdf = childSdf->resolveSdfInternal(project, currentTime, visited);
            outChildSdf.setSmoothness(childSdf->getSmoothness());
            outChildSdf.setEnabled(childSdf->getVisible());
            return true;
        }
        if (auto childCurveSdf = std::dynamic_pointer_cast<const CurveSdfAsset>(childAsset))
        {
            outChildSdf = childCurveSdf->resolveSdf(project, currentTime);
            outChildSdf.setSmoothness(childCurveSdf->getSmoothness());
            outChildSdf.setEnabled(childCurveSdf->getVisible());
            return true;
        }
        return false;
    };

    for (const auto& entry : addSdfChildren)
    {
        CADacomb::Sdf childResolved;
        if (resolveChildFn(entry.second, childResolved))
        {
            resolved.addChild(entry.second->getName(), childResolved, glm::inverse(entry.second->getWorldTransform()) * myWorld);
        }
    }
    for (const auto& entry : subtractSdfChildren)
    {
        CADacomb::Sdf childResolved;
        if (resolveChildFn(entry.second, childResolved))
        {
            resolved.subtractChild(entry.second->getName(), childResolved, glm::inverse(entry.second->getWorldTransform()) * myWorld);
        }
    }
    for (const auto& entry : intersectSdfChildren)
    {
        CADacomb::Sdf childResolved;
        if (resolveChildFn(entry.second, childResolved))
        {
            resolved.intersectChild(entry.second->getName(), childResolved, glm::inverse(entry.second->getWorldTransform()) * myWorld);
        }
    }

    visited.erase(myIdStr);
    return resolved;
}

CADacomb::AABB3 SdfAsset::resolveCombinedAABB(const Project& project) const
{
    std::unordered_set<std::string> visited;
    return resolveCombinedAABBInternal(project, visited);
}

CADacomb::AABB3 SdfAsset::resolveCombinedAABBInternal(const Project& project, std::unordered_set<std::string>& visited) const
{
    CADacomb::AABB3 combined = sdf.getAABB();
    std::string     myIdStr  = getId().toString();
    if (!visited.insert(myIdStr).second)
    {
        return combined;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        visited.erase(myIdStr);
        return combined;
    }

    glm::dmat4 invMyWorld = glm::inverse(getWorldTransform());
    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn || conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Attach || conn->getParentNodeId() != getId())
        {
            continue;
        }

        std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = getPort(conn->getParentPortId()).lock();
        if (!parentPort || parentPort->getClassName() != "SdfAddPort")
        {
            continue;
        }

        std::shared_ptr<const Asset> childAsset = project.getAsset(conn->getChildNodeId());
        if (!childAsset || !childAsset->getVisible() || visited.count(childAsset->getId().toString()) > 0)
        {
            continue;
        }

        CADacomb::AABB3 childBounds;
        if (auto childSdf = std::dynamic_pointer_cast<const SdfAsset>(childAsset))
        {
            childBounds = childSdf->resolveCombinedAABBInternal(project, visited);
        }
        else if (auto childCurveSdf = std::dynamic_pointer_cast<const CurveSdfAsset>(childAsset))
        {
            childBounds = childCurveSdf->resolveCombinedAABB(project);
        }
        else
        {
            continue;
        }

        glm::dmat4 childToMe = invMyWorld * childAsset->getWorldTransform();
        glm::dvec3 cmin      = childBounds.getMin();
        glm::dvec3 cmax      = childBounds.getMax();
        for (int xi = 0; xi < 2; xi++)
        {
            for (int yi = 0; yi < 2; yi++)
            {
                for (int zi = 0; zi < 2; zi++)
                {
                    glm::dvec3 corner(xi == 0 ? cmin.x : cmax.x, yi == 0 ? cmin.y : cmax.y, zi == 0 ? cmin.z : cmax.z);
                    glm::dvec3 transformed = glm::dvec3(childToMe * glm::dvec4(corner, 1.0));
                    combined.expand(transformed);
                }
            }
        }
    }

    visited.erase(myIdStr);
    return combined;
}

std::vector<CADacomb::GUID> SdfAsset::getLinkedInputAssetIds(const Project& project) const
{
    std::unordered_set<std::string> visited;
    std::vector<CADacomb::GUID>     linkedIds;
    collectLinkedInputAssetIds(project, visited, linkedIds);
    return linkedIds;
}

void SdfAsset::collectLinkedInputAssetIds(const Project& project, std::unordered_set<std::string>& visited, std::vector<CADacomb::GUID>& outIds) const
{
    std::string myIdStr = getId().toString();
    if (!visited.insert(myIdStr).second)
    {
        return;
    }

    std::shared_ptr<const CADacomb::SceneGraph::SceneGraph> graph = project.getSceneGraph().lock();
    if (!graph)
    {
        return;
    }

    for (const std::weak_ptr<const CADacomb::SceneGraph::PortConnection>& weakConn : graph->getConnections(getId()))
    {
        std::shared_ptr<const CADacomb::SceneGraph::PortConnection> conn = weakConn.lock();
        if (!conn)
        {
            continue;
        }

        if (conn->getMode() == CADacomb::SceneGraph::ConnectionMode::Attach)
        {
            if (conn->getParentNodeId() == getId())
            {
                std::shared_ptr<const CADacomb::SceneGraph::Port> parentPort = getPort(conn->getParentPortId()).lock();
                if (parentPort && parentPort->getType() == "Sdf")
                {
                    std::shared_ptr<const Asset> childAsset = project.getAsset(conn->getChildNodeId());
                    if (childAsset && visited.count(childAsset->getId().toString()) == 0)
                    {
                        if (auto childSdf = std::dynamic_pointer_cast<const SdfAsset>(childAsset))
                        {
                            outIds.push_back(childSdf->getId());
                            childSdf->collectLinkedInputAssetIds(project, visited, outIds);
                        }
                        else if (auto childCurveSdf = std::dynamic_pointer_cast<const CurveSdfAsset>(childAsset))
                        {
                            outIds.push_back(childCurveSdf->getId());
                            for (const CADacomb::GUID& nested : childCurveSdf->getLinkedInputAssetIds(project))
                            {
                                if (visited.insert(nested.toString()).second)
                                {
                                    outIds.push_back(nested);
                                }
                            }
                        }
                    }
                }
            }
            continue;
        }

        if (conn->getMode() != CADacomb::SceneGraph::ConnectionMode::Link)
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

        std::shared_ptr<const CADacomb::SceneGraph::Port> myPort = getPort(myPortId).lock();
        if (myPort && (myPort->getType() == "Number" || myPort->getType() == "Gradient"))
        {
            if (visited.insert(otherNodeId.toString()).second)
            {
                outIds.push_back(otherNodeId);
            }
        }
    }
}

nlohmann::json SdfAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json         json   = Asset::toJson(resourceStore);
    const CADacomb::AABB3& bounds = sdf.getAABB();

    json["AssetData"] = {
        {    "Version",                                                           1 },
        {    "Formula",                                   sdf.getFormula().toJson() },
        {  "BoundsMin", { bounds.getMin().x, bounds.getMin().y, bounds.getMin().z } },
        {  "BoundsMax", { bounds.getMax().x, bounds.getMax().y, bounds.getMax().z } },
        { "Smoothness",                                         sdf.getSmoothness() }
    };
    return json;
}

void SdfAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    sdf.setFormula(CADacomb::Formula::fromJson(assetData.at("Formula")));

    const nlohmann::json& minJson = assetData.at("BoundsMin");
    const nlohmann::json& maxJson = assetData.at("BoundsMax");
    sdf.setAABB(CADacomb::AABB3(glm::dvec3(minJson.at(0).get<double>(), minJson.at(1).get<double>(), minJson.at(2).get<double>()),
                                glm::dvec3(maxJson.at(0).get<double>(), maxJson.at(1).get<double>(), maxJson.at(2).get<double>())));
    sdf.setSmoothness(assetData.at("Smoothness").get<double>());

    markModified();
}

Polyglot::Node SdfAsset::toAPI() const
{
    std::map<std::string, Polyglot::Node> api = Asset::toAPI().asMap();
    api["getFormula"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(sdf.getFormula().toJson()); });
    api["getAABB"]    = std::function<Polyglot::Node(const Polyglot::Node&)>(
      [this](const Polyglot::Node&) -> Polyglot::Node
      {
          const CADacomb::AABB3&                bounds = sdf.getAABB();
          std::map<std::string, Polyglot::Node> result;
          result["min"] = Polyglot::Node(nlohmann::json::array({ bounds.getMin().x, bounds.getMin().y, bounds.getMin().z }));
          result["max"] = Polyglot::Node(nlohmann::json::array({ bounds.getMax().x, bounds.getMax().y, bounds.getMax().z }));
          return Polyglot::Node(result);
      });
    api["getSmoothness"] = std::function<Polyglot::Node(const Polyglot::Node&)>([this](const Polyglot::Node&) -> Polyglot::Node { return Polyglot::Node(sdf.getSmoothness()); });
    return Polyglot::Node(api);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include <cassert>

#include <cassert>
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
