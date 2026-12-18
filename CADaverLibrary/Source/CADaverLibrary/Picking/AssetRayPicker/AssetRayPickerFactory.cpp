#include "Picking/AssetRayPicker/AssetRayPickerFactory.h"

#include "Picking/AssetRayPicker/CadAssetRayPicker.h"
#include "Picking/AssetRayPicker/CurveAssetRayPicker.h"
#include "Picking/AssetRayPicker/Joint/JointAssetRayPicker.h"
#include "Picking/AssetRayPicker/Node/NodeAssetRayPicker.h"
#include "Picking/AssetRayPicker/SdfAssetRayPicker.h"
#include "Picking/AssetRayPicker/TextureAssetRayPicker.h"
#include "Picking/AssetRayPicker/TriangulationAssetRayPicker.h"
#include "Picking/AssetRayPicker/VectorGraphicsAssetRayPicker.h"
#include "Picking/AssetRayPicker/VoxelAssetRayPicker.h"

AssetRayPickerFactory::AssetRayPickerFactory()
{
    registerPickers();
}

AssetRayPickerFactory::~AssetRayPickerFactory() {}

std::unique_ptr<AssetRayPicker> AssetRayPickerFactory::create(const std::string& assetType) const
{
    auto it = creators.find(assetType);
    if (it != creators.end() && it->second)
    {
        return it->second();
    }

    return nullptr;
}

void AssetRayPickerFactory::registerPicker(const std::string& assetType, std::function<std::unique_ptr<AssetRayPicker>()> creator)
{
    creators[assetType] = std::move(creator);
}

void AssetRayPickerFactory::registerPickers()
{
    registerPicker("Triangulation", []() { return std::make_unique<TriangulationAssetRayPicker>(); });
    registerPicker("Cad", []() { return std::make_unique<CadAssetRayPicker>(); });
    registerPicker("Curve", []() { return std::make_unique<CurveAssetRayPicker>(); });
    registerPicker("Joint", []() { return std::make_unique<JointAssetRayPicker>(); });
    registerPicker("Node", []() { return std::make_unique<NodeAssetRayPicker>(); });
    registerPicker("Sdf", []() { return std::make_unique<SdfAssetRayPicker>(); });
    registerPicker("CurveSdf", []() { return std::make_unique<SdfAssetRayPicker>(); });
    registerPicker("Texture", []() { return std::make_unique<TextureAssetRayPicker>(); });
    registerPicker("VectorGraphics", []() { return std::make_unique<VectorGraphicsAssetRayPicker>(); });
    registerPicker("Voxel1Bit", []() { return std::make_unique<VoxelAssetRayPicker>(); });
    registerPicker("Voxel8Bit", []() { return std::make_unique<VoxelAssetRayPicker>(); });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetRayPickerFactory/CreatePickers")
{
    AssetRayPickerFactory factory;
    CHECK(factory.create("Triangulation") != nullptr);
    CHECK(factory.create("Cad") != nullptr);
    CHECK(factory.create("Curve") != nullptr);
    CHECK(factory.create("Joint") != nullptr);
    CHECK(factory.create("Sdf") != nullptr);
    CHECK(factory.create("Texture") != nullptr);
    CHECK(factory.create("VectorGraphics") != nullptr);
    CHECK(factory.create("Voxel1Bit") != nullptr);
    CHECK(factory.create("Voxel8Bit") != nullptr);
    CHECK(factory.create("Unknown") == nullptr);
}
#endif
