#include "Snapshot/Details/AssetDetailsFactory.h"

#include "Snapshot/Details/General/ColorGradientDetailsCollector.h"
#include "Snapshot/Details/General/ConstantNumberDetailsCollector.h"
#include "Snapshot/Details/General/GradientDetailsCollector.h"
#include "Snapshot/Details/General/SkeletonDetailsCollector.h"
#include "Snapshot/Details/General/TextNoteDetailsCollector.h"
#include "Snapshot/Details/General/TextureDetailsCollector.h"
#include "Snapshot/Details/General/VectorGraphicsDetailsCollector.h"
#include "Snapshot/Details/Geometry/CadDetailsCollector.h"
#include "Snapshot/Details/Geometry/CurveDetailsCollector.h"
#include "Snapshot/Details/Geometry/CurveSdfDetailsCollector.h"
#include "Snapshot/Details/Geometry/SdfDetailsCollector.h"
#include "Snapshot/Details/Geometry/SplitCurveDetailsCollector.h"
#include "Snapshot/Details/Geometry/TriangulationDetailsCollector.h"
#include "Snapshot/Details/Geometry/Voxel1BitDetailsCollector.h"
#include "Snapshot/Details/Geometry/Voxel8BitDetailsCollector.h"
#include "Snapshot/Details/Joint/JointBreakDetailsCollector.h"
#include "Snapshot/Details/Joint/JointDetailsCollector.h"
#include "Snapshot/Details/Joint/JointLimitDetailsCollector.h"
#include "Snapshot/Details/Joint/JointMotorDetailsCollector.h"
#include "Snapshot/Details/Resource/AnimationDetailsCollector.h"
#include "Snapshot/Details/Resource/ColorTableDetailsCollector.h"
#include "Snapshot/Details/Resource/FaceValuesDetailsCollector.h"
#include "Snapshot/Details/Resource/RigidBodyDetailsCollector.h"
#include "Snapshot/Details/Resource/SoftBodyDetailsCollector.h"
#include "Snapshot/Details/Resource/TextureResourceDetailsCollector.h"
#include "Snapshot/Details/Resource/TriangulationSkinningDetailsCollector.h"
#include "Snapshot/Details/Resource/UVDetailsCollector.h"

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
    registerCollector("FaceValuesResource", []() { return std::make_unique<FaceValuesDetailsCollector>(); });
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
