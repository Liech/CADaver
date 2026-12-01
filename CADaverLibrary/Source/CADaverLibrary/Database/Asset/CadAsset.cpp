#include "Database/Asset/CadAsset.h"

#include "CADacomb/CAD/Interface/Shape.h"
#include "CADacomb/CAD/Interface/TessellationOptions.h"
#include "CADacomb/CAD/Sm/KernelSm.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

CadAsset::CadAsset()
  : triangulation(std::make_unique<CADacomb::Triangulation>())
{
}

CadAsset::~CadAsset() {}

std::string CadAsset::getType() const
{
    return "Cad";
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
    markModified();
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
    if (cadShape)
    {
        CADacomb::CAD::KernelSm            kernel;
        CADacomb::CAD::TessellationOptions options;
        options.setChordHeightTolerance(0.1);
        triangulation = kernel.tessellate(*cadShape, options);
    }
    else
    {
        triangulation.reset();
    }
    markModified();
}

nlohmann::json CadAsset::toJson(CADacomb::Scene::ResourceStore& resourceStore) const
{
    nlohmann::json json = Asset::toJson(resourceStore);

    std::string resourceKey;
    if (cadShape != nullptr)
    {
        CADacomb::CAD::KernelSm kernel;
        std::string             tempPath = (std::filesystem::temp_directory_path() / ("cadaver_temp_" + CADacomb::GUID::random().toString() + ".step")).string();
        kernel.saveStepFile(*cadShape, tempPath, getName());

        std::vector<uint8_t> bytes;
        {
            std::ifstream tempIn(tempPath, std::ios::binary | std::ios::ate);
            if (!tempIn.is_open())
            {
                std::filesystem::remove(tempPath);
                throw std::runtime_error("Failed to read temporary STEP file: " + tempPath);
            }
            std::streamsize size = tempIn.tellg();
            tempIn.seekg(0, std::ios::beg);
            std::vector<char> buffer(static_cast<size_t>(size));
            tempIn.read(buffer.data(), size);
            bytes.assign(buffer.begin(), buffer.end());
        }
        std::filesystem::remove(tempPath);
        resourceKey = resourceStore.write(getId().toString() + ".step", bytes);
    }

    json["AssetData"] = {
        {     "Version",                                         1 },
        { "ResourceKey",                               resourceKey },
        {   "MeshColor", { meshColor.x, meshColor.y, meshColor.z } }
    };
    return json;
}

void CadAsset::fromJson(const nlohmann::json& json, const CADacomb::Scene::ResourceStore& resourceStore)
{
    Asset::fromJson(json, resourceStore);

    const nlohmann::json& assetData = json.at("AssetData");
    int                   version   = assetData.at("Version").get<int>();
    if (version != 1)
    {
        throw std::runtime_error("Unsupported CadAsset version");
    }

    const nlohmann::json& colorJson = assetData.at("MeshColor");
    meshColor                       = glm::vec3(colorJson.at(0).get<float>(), colorJson.at(1).get<float>(), colorJson.at(2).get<float>());

    std::string resourceKey = assetData.at("ResourceKey").get<std::string>();
    if (!resourceKey.empty())
    {
        std::vector<uint8_t> bytes    = resourceStore.read(resourceKey);
        std::string          tempPath = (std::filesystem::temp_directory_path() / ("cadaver_temp_" + CADacomb::GUID::random().toString() + ".step")).string();
        {
            std::ofstream tempOut(tempPath, std::ios::binary | std::ios::trunc);
            if (!tempOut.is_open())
            {
                throw std::runtime_error("Failed to write temporary STEP file: " + tempPath);
            }
            std::string str(bytes.begin(), bytes.end());
            tempOut.write(str.data(), static_cast<std::streamsize>(str.size()));
        }

        CADacomb::CAD::KernelSm                            kernel;
        std::vector<std::unique_ptr<CADacomb::CAD::Shape>> shapes = kernel.loadStepFile(tempPath);
        std::filesystem::remove(tempPath);

        if (shapes.empty() || !shapes[0])
        {
            throw std::runtime_error("Failed to decode STEP resource: " + resourceKey);
        }
        setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(shapes[0])));
    }
    else
    {
        cadShape.reset();
        triangulation = std::make_unique<CADacomb::Triangulation>();
        markModified();
    }
}

#ifdef ISTESTPROJECT
#include "CADacomb/CAD/Interface/Solid.h"
#include "CADacomb/Scene/Storage/MemoryResourceStore.h"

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
    auto                    box = kernel.createBox(glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(2.0, 3.0, 4.0));

    CadAsset original;
    original.setName("BlockCad");
    original.setMeshColor(glm::vec3(0.4f, 0.5f, 0.6f));
    original.setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(std::move(box)));

    CADacomb::Scene::MemoryResourceStore store;
    nlohmann::json                       json = original.toJson(store);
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
