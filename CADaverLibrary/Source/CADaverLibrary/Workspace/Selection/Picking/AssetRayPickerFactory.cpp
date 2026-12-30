#include "Workspace/Selection/Picking/AssetRayPickerFactory.h"

#include "Geometry/Cad/CadAssetRayPicker.h"
#include "Geometry/Curve/CurveAssetRayPicker.h"
#include "Geometry/Sdf/CurveSdfAssetRayPicker.h"
#include "Geometry/Sdf/SdfAssetRayPicker.h"
#include "Geometry/Triangulation/TriangulationAssetRayPicker.h"
#include "Geometry/Voxel/VoxelAssetRayPicker.h"
#include "Physics/Joint/JointAssetRayPicker.h"
#include "Physics/RigidBody/RigidBodyAssetRayPicker.h"
#include "Region/BoxRegionAssetRayPicker.h"
#include "Region/Rect/RectRegionAssetRayPicker.h"
#include "Resources/Texture/TextureAssetRayPicker.h"
#include "Resources/VectorGraphics/VectorGraphicsAssetRayPicker.h"
#include "Workspace/SceneGraph/NodeAssetRayPicker.h"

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
    registerPicker("BoxRegion", []() { return std::make_unique<BoxRegionAssetRayPicker>(); });
    registerPicker("RectRegion", []() { return std::make_unique<RectRegionAssetRayPicker>(); });
    registerPicker("Triangulation", []() { return std::make_unique<TriangulationAssetRayPicker>(); });
    registerPicker("Cad", []() { return std::make_unique<CadAssetRayPicker>(); });
    registerPicker("Curve", []() { return std::make_unique<CurveAssetRayPicker>(); });
    registerPicker("Joint", []() { return std::make_unique<JointAssetRayPicker>(); });
    registerPicker("RigidBody", []() { return std::make_unique<RigidBodyAssetRayPicker>(); });
    registerPicker("Node", []() { return std::make_unique<NodeAssetRayPicker>(); });
    registerPicker("Sdf", []() { return std::make_unique<SdfAssetRayPicker>(); });
    registerPicker("CurveSdf", []() { return std::make_unique<CurveSdfAssetRayPicker>(); });
    registerPicker("TextureResource", []() { return std::make_unique<TextureAssetRayPicker>(); });
    registerPicker("VectorGraphicsResource", []() { return std::make_unique<VectorGraphicsAssetRayPicker>(); });
    registerPicker("Voxel1Bit", []() { return std::make_unique<VoxelAssetRayPicker>(); });
    registerPicker("Voxel8Bit", []() { return std::make_unique<VoxelAssetRayPicker>(); });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetRayPickerFactory/CreatePickers")
{
    AssetRayPickerFactory factory;
    CHECK(factory.create("BoxRegion") != nullptr);
    CHECK(factory.create("RectRegion") != nullptr);
    CHECK(factory.create("Triangulation") != nullptr);
    CHECK(factory.create("Cad") != nullptr);
    CHECK(factory.create("Curve") != nullptr);
    CHECK(factory.create("Joint") != nullptr);
    CHECK(factory.create("RigidBody") != nullptr);
    CHECK(factory.create("Sdf") != nullptr);
    CHECK(factory.create("TextureResource") != nullptr);
    CHECK(factory.create("VectorGraphicsResource") != nullptr);
    CHECK(factory.create("Voxel1Bit") != nullptr);
    CHECK(factory.create("Voxel8Bit") != nullptr);
    CHECK(factory.create("Unknown") == nullptr);
}
#endif
