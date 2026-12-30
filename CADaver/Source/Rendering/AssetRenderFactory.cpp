#include "AssetRenderFactory.h"

#include "Asset/CurveAssetRenderer.h"
#include "Asset/JointAssetRenderer.h"
#include "Asset/NodeAssetRenderer.h"
#include "Asset/SdfAssetRenderer.h"
#include "Asset/Specialized/BoxRegionAssetRenderer.h"
#include "Asset/Specialized/RectRegionAssetRenderer.h"
#include "Asset/Specialized/RigidBodyAssetRenderer.h"
#include "Asset/Specialized/SplitCurveAssetRenderer.h"
#include "Asset/StepAssetRenderer.h"
#include "Asset/TextureAssetRenderer.h"
#include "Asset/TriangulationAssetRenderer.h"
#include "Asset/VectorGraphicsAssetRenderer.h"
#include "Asset/VoxelAsset1BitRenderer.h"
#include "Asset/VoxelAsset8BitRenderer.h"
#include "AssetRenderer.h"

AssetRenderFactory::AssetRenderFactory()
{
    registerRenderers();
}

AssetRenderFactory::~AssetRenderFactory() {}

AssetRenderFactory& AssetRenderFactory::getInstance()
{
    static AssetRenderFactory instance;
    return instance;
}

std::shared_ptr<AssetRenderer> AssetRenderFactory::create(const std::string& type) const
{
    auto it = renderMap.find(type);
    if (it != renderMap.end() && it->second)
    {
        return it->second();
    }
    return nullptr;
}

void AssetRenderFactory::registerRenderer(const std::string& type, std::function<std::shared_ptr<AssetRenderer>()> creator)
{
    renderMap[type] = std::move(creator);
}

void AssetRenderFactory::registerRenderers()
{
    registerRenderer("BoxRegion", []() { return std::make_shared<BoxRegionAssetRenderer>(); });
    registerRenderer("RectRegion", []() { return std::make_shared<RectRegionAssetRenderer>(); });
    registerRenderer("Triangulation", []() { return std::make_shared<TriangulationAssetRenderer>(); });
    registerRenderer("Cad", []() { return std::make_shared<StepAssetRenderer>(); });
    registerRenderer("Curve", []() { return std::make_shared<CurveAssetRenderer>(); });
    registerRenderer("SplitCurve", []() { return std::make_shared<SplitCurveAssetRenderer>(); });
    registerRenderer("Joint", []() { return std::make_shared<JointAssetRenderer>(); });
    registerRenderer("Node", []() { return std::make_shared<NodeAssetRenderer>(); });
    registerRenderer("RigidBody", []() { return std::make_shared<RigidBodyAssetRenderer>(); });
    registerRenderer("Sdf", []() { return std::make_shared<SdfAssetRenderer>(); });
    registerRenderer("CurveSdf", []() { return std::make_shared<SdfAssetRenderer>(); });
    registerRenderer("TextureResource", []() { return std::make_shared<TextureAssetRenderer>(); });
    registerRenderer("VectorGraphicsResource", []() { return std::make_shared<VectorGraphicsAssetRenderer>(); });
    registerRenderer("Voxel1Bit", []() { return std::make_shared<VoxelAsset1BitRenderer>(); });
    registerRenderer("Voxel8Bit", []() { return std::make_shared<VoxelAsset8BitRenderer>(); });
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("AssetRenderFactory/SingletonInstance")
{
    auto& instance1 = AssetRenderFactory::getInstance();
    auto& instance2 = AssetRenderFactory::getInstance();
    CHECK(&instance1 == &instance2);
}

TEST_CASE("AssetRenderFactory/CreateUnknownType")
{
    AssetRenderFactory factory;
    auto               renderer = factory.create("UnknownType");
    CHECK(renderer == nullptr);
}
#endif
