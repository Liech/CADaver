#include "Geometry/Cad/CadAsset.h"
#include <cassert>
#include "CADacomb/Core/Binary/Storage/ResourceStore.h"
#include "CADacomb/Core/Util/AABB3.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"

#include "CADacomb/Geometry/CAD/Interface/Kernel/TessellationOptions.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Shape.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Physics/PhysicsTargetPort.h"
#include <cassert>

#include <cassert>
#include <sstream>
#include <stdexcept>

CadAsset::CadAsset()
  : triangulation(std::make_unique<CADacomb::Triangulation>())
{
    auto origin = std::make_shared<CADacomb::SceneGraph::OriginPort>();
    origin->setName("Origin");
    addPort(origin);

    auto children = std::make_shared<CADacomb::SceneGraph::BasePort>();
    children->setName("Children");
    addPort(children);

    addPort(std::make_unique<PhysicsTargetPort>());
}

CadAsset::~CadAsset() {}

std::string CadAsset::getType() const
{
    return "Cad";
}

std::string CadAsset::getDescription() const
{
    return "Asset: Cad\nPurpose: CAD model geometry with tessellated mesh. Stores boundary-representation CAD geometry together with its tessellated triangle mesh used for display and conversion.";
}

const CADacomb::CAD::Shape& CadAsset::getCadShape() const
{
    return *cadShape;
}

CADacomb::CAD::Shape& CadAsset::getCadShape()
{
    return *cadShape;
}

void CadAsset::setCadShape(std::shared_ptr<CADacomb::CAD::Shape> shape)
{
    cadShape = std::move(shape);
    triangulateShape();
}

const CADacomb::Triangulation& CadAsset::getTriangulation() const
{
    return *triangulation;
}

CADacomb::Triangulation& CadAsset::getTriangulation()
{
    return *triangulation;
}

void CadAsset::setTriangulation(std::unique_ptr<CADacomb::Triangulation> tri)
{
    triangulation = std::move(tri);
    triangleFaceIndices.clear();
    markModified();
}

const std::vector<size_t>& CadAsset::getTriangleFaceIndices() const
{
    return triangleFaceIndices;
}

const glm::vec3& CadAsset::getMeshColor() const
{
    return meshColor;
}

void CadAsset::setMeshColor(const glm::vec3& color)
{
    meshColor = color;
    markModified();
}

size_t CadAsset::getSizeInBytes() const
{
    size_t size = sizeof(CadAsset);
    size += getName().capacity();

    if (triangulation)
    {
        size += sizeof(CADacomb::Triangulation);
        size += triangulation->vertices.capacity() * sizeof(glm::dvec3);
        size += triangulation->indices.capacity() * sizeof(size_t);
    }

    if (cadShape)
    {
        size += sizeof(CADacomb::CAD::Shape);
    }

    return size;
}

void CadAsset::triangulateShape()
{
    triangleFaceIndices.clear();
    if (cadShape)
    {
        CADacomb::CAD::KernelSm            kernel;
        CADacomb::CAD::TessellationOptions options;
        options.setChordHeightTolerance(0.1);
        triangulation = kernel.getTessellator().tessellateWithFaceIndices(*cadShape, options, triangleFaceIndices);
    }
    else
    {
        triangulation.reset();
    }
    markModified();
}

nlohmann::json CadAsset::toJson(CADacomb::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    std::string resourceKey;
    if (cadShape != nullptr && !cadShape->getChildren().empty())
    {
        CADacomb::CAD::KernelSm kernel;
        std::ostringstream      stream(std::ios::binary);
        kernel.getStepIO().saveStepStream(*cadShape, stream, getName());
        std::string          stepStr = stream.str();
        std::vector<uint8_t> bytes(stepStr.begin(), stepStr.end());
        resourceKey = resourceStore.write(getId().toString() + ".step", bytes);
    }

    json["AssetData"] = {
        {     "Version",                                         1 },
        { "ResourceKey",                               resourceKey },
        {   "MeshColor", { meshColor.x, meshColor.y, meshColor.z } }
    };
    return json;
}

void CadAsset::fromJson(const nlohmann::json& json, const CADacomb::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    assert(assetData.at("Version").get<int>() == 1);

    const nlohmann::json& colorJson = assetData.at("MeshColor");
    meshColor                       = glm::vec3(colorJson.at(0).get<float>(), colorJson.at(1).get<float>(), colorJson.at(2).get<float>());

    std::string                                        resourceKey = assetData.at("ResourceKey").get<std::string>();
    std::vector<uint8_t>                               bytes       = resourceStore.read(resourceKey);
    std::istringstream                                 stream(std::string(bytes.begin(), bytes.end()), std::ios::binary);
    CADacomb::CAD::KernelSm                            kernel;
    std::vector<std::unique_ptr<CADacomb::CAD::Shape>> shapes = kernel.getStepIO().loadStepStream(stream);
    setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(shapes.at(0))));
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"
#include <cassert>

#include <cassert>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadAsset/getSizeInBytes")
{
    CadAsset asset;
    asset.setName("TestCad");
    CHECK(asset.getType() == "Cad");
    REQUIRE(asset.getSizeInBytes() >= sizeof(CadAsset));
}

TEST_CASE("CadAsset/JsonRoundTripWithResourceStore")
{
    CADacomb::CAD::KernelSm kernel;
    auto                    box = kernel.getShapeBuilder().createBox(glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(2.0, 3.0, 4.0));

    CadAsset original;
    original.setName("BlockCad");
    original.setMeshColor(glm::vec3(0.4f, 0.5f, 0.6f));
    original.setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    CADacomb::MemoryResourceStore store;
    nlohmann::json                json = original.toJson(store);
    CHECK(store.exists(original.getId().toString() + ".step"));

    CadAsset restored;
    restored.fromJson(json, store);

    CHECK(restored.getId() == original.getId());
    CHECK(restored.getName() == "BlockCad");
    CHECK(restored.getMeshColor().x == Catch::Approx(0.4f));
    CHECK(restored.getMeshColor().z == Catch::Approx(0.6f));
    CADacomb::AABB3 bounds = restored.getCadShape().getAABB();
    CHECK(bounds.getMax().x == Catch::Approx(2.0).margin(1e-4));
    CHECK(bounds.getMax().y == Catch::Approx(3.0).margin(1e-4));
    CHECK(bounds.getMax().z == Catch::Approx(4.0).margin(1e-4));
}
#endif
