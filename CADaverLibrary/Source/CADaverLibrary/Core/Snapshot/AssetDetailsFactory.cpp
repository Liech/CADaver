#include "Core/Snapshot/AssetDetailsFactory.h"

#include "Resources/Gradient/ColorGradientDetailsCollector.h"
#include "Core/Snapshot/AssetDetailsCollector.h"
#include "Resources/Number/ConstantNumberDetailsCollector.h"
#include "Resources/Gradient/GradientDetailsCollector.h"
#include "Animation/SkeletonDetailsCollector.h"
#include "Resources/TextNote/TextNoteDetailsCollector.h"
#include "Resources/Texture/TextureDetailsCollector.h"
#include "Resources/VectorGraphics/VectorGraphicsDetailsCollector.h"
#include "Geometry/Cad/CadDetailsCollector.h"
#include "Region/BoxRegionDetailsCollector.h"
#include "Geometry/Curve/CurveDetailsCollector.h"
#include "Geometry/Sdf/CurveSdfDetailsCollector.h"
#include "Geometry/Sdf/SdfDetailsCollector.h"
#include "Geometry/Curve/SplitCurveDetailsCollector.h"
#include "Geometry/Triangulation/TriangulationDetailsCollector.h"
#include "Geometry/Voxel/Voxel1BitDetailsCollector.h"
#include "Geometry/Voxel/Voxel8BitDetailsCollector.h"
#include "Physics/Joint/Details/JointBreakDetailsCollector.h"
#include "Physics/Joint/Details/JointDetailsCollector.h"
#include "Physics/Joint/Details/JointLimitDetailsCollector.h"
#include "Physics/Joint/Details/JointMotorDetailsCollector.h"
#include "Animation/AnimationDetailsCollector.h"
#include "Resources/ColorTable/ColorTableDetailsCollector.h"
#include "Resources/Material/MaterialDetailsCollector.h"
#include "Geometry/Triangulation/Attributes/FaceValuesDetailsCollector.h"
#include "Physics/CollisionShape/CollisionShapeDetailsCollector.h"
#include "Physics/RigidBody/RigidBodyDetailsCollector.h"
#include "Physics/SoftBody/SoftBodyDetailsCollector.h"
#include "Resources/Texture/TextureResourceDetailsCollector.h"
#include "Animation/Skinning/TriangulationSkinningDetailsCollector.h"
#include "Geometry/Triangulation/Attributes/UVDetailsCollector.h"

#include <utility>

AssetDetailsFactory::AssetDetailsFactory()
{
    registerBuiltins();
}

AssetDetailsFactory::~AssetDetailsFactory() {}

AssetDetailsFactory& AssetDetailsFactory::getInstance()
{
    static AssetDetailsFactory instance;
    return instance;
}

void AssetDetailsFactory::registerCollector(const std::string& assetType, std::function<std::unique_ptr<AssetDetailsCollector>()> creator)
{
    if (creator)
    {
        creators[assetType] = std::move(creator);
    }
}

std::unique_ptr<AssetDetailsCollector> AssetDetailsFactory::create(const std::string& assetType) const
{
    std::unordered_map<std::string, std::function<std::unique_ptr<AssetDetailsCollector>()>>::const_iterator it = creators.find(assetType);
    if (it != creators.end() && it->second)
    {
        return it->second();
    }
    return nullptr;
}

void AssetDetailsFactory::registerBuiltins()
{
    registerCollector("BoxRegion", []() { return std::make_unique<BoxRegionDetailsCollector>(); });
    registerCollector("Cad", []() { return std::make_unique<CadDetailsCollector>(); });
    registerCollector("Curve", []() { return std::make_unique<CurveDetailsCollector>(); });
    registerCollector("CurveSdf", []() { return std::make_unique<CurveSdfDetailsCollector>(); });
    registerCollector("Sdf", []() { return std::make_unique<SdfDetailsCollector>(); });
    registerCollector("SplitCurve", []() { return std::make_unique<SplitCurveDetailsCollector>(); });
    registerCollector("Triangulation", []() { return std::make_unique<TriangulationDetailsCollector>(); });
    registerCollector("Voxel1Bit", []() { return std::make_unique<Voxel1BitDetailsCollector>(); });
    registerCollector("Voxel8Bit", []() { return std::make_unique<Voxel8BitDetailsCollector>(); });

    registerCollector("AnimationResource", []() { return std::make_unique<AnimationDetailsCollector>(); });
    registerCollector("ColorTableResource", []() { return std::make_unique<ColorTableDetailsCollector>(); });
    registerCollector("MaterialResource", []() { return std::make_unique<MaterialDetailsCollector>(); });
    registerCollector("FaceValuesResource", []() { return std::make_unique<FaceValuesDetailsCollector>(); });
    registerCollector("CollisionShapeResource", []() { return std::make_unique<CollisionShapeDetailsCollector>(); });
    registerCollector("RigidBodyResource", []() { return std::make_unique<RigidBodyDetailsCollector>(); });
    registerCollector("SoftBodyResource", []() { return std::make_unique<SoftBodyDetailsCollector>(); });
    registerCollector("TextureResource", []() { return std::make_unique<TextureResourceDetailsCollector>(); });
    registerCollector("TriangulationSkinningResource", []() { return std::make_unique<TriangulationSkinningDetailsCollector>(); });
    registerCollector("UVResource", []() { return std::make_unique<UVDetailsCollector>(); });

    registerCollector("Joint", []() { return std::make_unique<JointDetailsCollector>(); });
    registerCollector("JointBreakResource", []() { return std::make_unique<JointBreakDetailsCollector>(); });
    registerCollector("JointLimitResource", []() { return std::make_unique<JointLimitDetailsCollector>(); });
    registerCollector("JointMotorResource", []() { return std::make_unique<JointMotorDetailsCollector>(); });

    registerCollector("ColorGradient", []() { return std::make_unique<ColorGradientDetailsCollector>(); });
    registerCollector("ConstantNumber", []() { return std::make_unique<ConstantNumberDetailsCollector>(); });
    registerCollector("Gradient", []() { return std::make_unique<GradientDetailsCollector>(); });
    registerCollector("Skeleton", []() { return std::make_unique<SkeletonDetailsCollector>(); });
    registerCollector("TextNote", []() { return std::make_unique<TextNoteDetailsCollector>(); });
    registerCollector("Texture", []() { return std::make_unique<TextureDetailsCollector>(); });
    registerCollector("VectorGraphics", []() { return std::make_unique<VectorGraphicsDetailsCollector>(); });
}
