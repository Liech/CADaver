#include "Core/Database/CadaverPorts.h"

#include "CADacomb/Scene/SceneGraph/Port/PortColorRegistry.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "Geometry/Curve/CurvePort.h"
#include "Geometry/Curve/CurveSourcePort.h"
#include "Geometry/Curve/CurveTargetPort.h"
#include "Geometry/Sdf/Ports/SdfAddPort.h"
#include "Geometry/Sdf/Ports/SdfIntersectPort.h"
#include "Geometry/Sdf/Ports/SdfSourcePort.h"
#include "Geometry/Sdf/Ports/SdfSubtractPort.h"
#include "Region/BoxRegionSourcePort.h"
#include "Region/BoxRegionTargetPort.h"
#include "Region/Ports/PlanarSourcePort.h"
#include "Region/Ports/PlanarTargetPort.h"
#include "Region/Ports/VolumeSourcePort.h"
#include "Region/Ports/VolumeTargetPort.h"
#include "Region/Rect/RectRegionSourcePort.h"
#include "Region/Rect/RectRegionTargetPort.h"
#include "Resources/Gradient/ColorGradientSourcePort.h"
#include "Resources/Gradient/GradientSourcePort.h"
#include "Resources/Gradient/GradientTargetPort.h"
#include "Resources/Number/NumberSourcePort.h"
#include "Resources/Number/NumberTargetPort.h"

#include "Animation/AnimationSourcePort.h"
#include "Animation/AnimationTargetPort.h"
#include "Animation/SkeletonSourcePort.h"
#include "Animation/SkeletonTargetPort.h"
#include "Animation/Skinning/SkinningSourcePort.h"
#include "Animation/Skinning/SkinningTargetPort.h"
#include "Geometry/Triangulation/Attributes/FaceValuesSourcePort.h"
#include "Geometry/Triangulation/Attributes/FaceValuesTargetPort.h"
#include "Geometry/Triangulation/Attributes/UVSourcePort.h"
#include "Geometry/Triangulation/Attributes/UVTargetPort.h"
#include "Physics/CollisionShape/CollisionShapeSourcePort.h"
#include "Physics/CollisionShape/CollisionShapeTargetPort.h"
#include "Physics/Joint/Ports/JointBreakSourcePort.h"
#include "Physics/Joint/Ports/JointBreakTargetPort.h"
#include "Physics/Joint/Ports/JointLimitSourcePort.h"
#include "Physics/Joint/Ports/JointLimitTargetPort.h"
#include "Physics/Joint/Ports/JointMotorSourcePort.h"
#include "Physics/Joint/Ports/JointMotorTargetPort.h"
#include "Physics/Joint/SingleBasePort.h"
#include "Physics/SoftBody/SoftBodySourcePort.h"
#include "Physics/SoftBody/SoftBodyTargetPort.h"
#include "Resources/ColorTable/ColorTableSourcePort.h"
#include "Resources/ColorTable/ColorTableTargetPort.h"
#include "Resources/Material/MaterialSourcePort.h"
#include "Resources/Material/MaterialTargetPort.h"
#include "Resources/TextNote/TextSourcePort.h"
#include "Resources/Texture/TextureSourcePort.h"
#include "Resources/Texture/TextureTargetPort.h"

#include <mutex>

CadaverPorts::CadaverPorts() {}

CadaverPorts::~CadaverPorts() {}

void CadaverPorts::registerPorts()
{
    static std::once_flag onceFlag;
    std::call_once(onceFlag,
                   []()
                   {
                       CADacomb::SceneGraph::PortFactory& factory = CADacomb::SceneGraph::PortFactory::instance();
                       factory.registerPort("TextureSourcePort", []() { return std::make_unique<TextureSourcePort>(); });
                       factory.registerPort("TextureTargetPort", []() { return std::make_unique<TextureTargetPort>(); });
                       factory.registerPort("TextSourcePort", []() { return std::make_unique<TextSourcePort>(); });
                       factory.registerPort("SoftBodySourcePort", []() { return std::make_unique<SoftBodySourcePort>(); });
                       factory.registerPort("SoftBodyTargetPort", []() { return std::make_unique<SoftBodyTargetPort>(); });
                       factory.registerPort("CollisionShapeSourcePort", []() { return std::make_unique<CollisionShapeSourcePort>(); });
                       factory.registerPort("CollisionShapeTargetPort", []() { return std::make_unique<CollisionShapeTargetPort>(); });
                       factory.registerPort("UVSourcePort", []() { return std::make_unique<UVSourcePort>(); });
                       factory.registerPort("UVTargetPort", []() { return std::make_unique<UVTargetPort>(); });
                       factory.registerPort("FaceValuesSourcePort", []() { return std::make_unique<FaceValuesSourcePort>(); });
                       factory.registerPort("FaceValuesTargetPort", []() { return std::make_unique<FaceValuesTargetPort>(); });
                       factory.registerPort("ColorTableSourcePort", []() { return std::make_unique<ColorTableSourcePort>(); });
                       factory.registerPort("ColorTableTargetPort", []() { return std::make_unique<ColorTableTargetPort>(); });
                       factory.registerPort("MaterialSourcePort", []() { return std::make_unique<MaterialSourcePort>(); });
                       factory.registerPort("MaterialTargetPort", []() { return std::make_unique<MaterialTargetPort>(); });
                       factory.registerPort("SkinningSourcePort", []() { return std::make_unique<SkinningSourcePort>(); });
                       factory.registerPort("SkinningTargetPort", []() { return std::make_unique<SkinningTargetPort>(); });
                       factory.registerPort("SkeletonSourcePort", []() { return std::make_unique<SkeletonSourcePort>(); });
                       factory.registerPort("SkeletonTargetPort", []() { return std::make_unique<SkeletonTargetPort>(); });
                       factory.registerPort("AnimationSourcePort", []() { return std::make_unique<AnimationSourcePort>(); });
                       factory.registerPort("AnimationTargetPort", []() { return std::make_unique<AnimationTargetPort>(); });
                       factory.registerPort("SingleBasePort", []() { return std::make_unique<SingleBasePort>(); });
                       factory.registerPort("CurvePort", []() { return std::make_unique<CurvePort>(); });
                       factory.registerPort("JointLimitSourcePort", []() { return std::make_unique<JointLimitSourcePort>(); });
                       factory.registerPort("JointLimitTargetPort", []() { return std::make_unique<JointLimitTargetPort>(); });
                       factory.registerPort("JointMotorSourcePort", []() { return std::make_unique<JointMotorSourcePort>(); });
                       factory.registerPort("JointMotorTargetPort", []() { return std::make_unique<JointMotorTargetPort>(); });
                       factory.registerPort("JointBreakSourcePort", []() { return std::make_unique<JointBreakSourcePort>(); });
                       factory.registerPort("JointBreakTargetPort", []() { return std::make_unique<JointBreakTargetPort>(); });
                       factory.registerPort("GradientSourcePort", []() { return std::make_unique<GradientSourcePort>(); });
                       factory.registerPort("GradientTargetPort", []() { return std::make_unique<GradientTargetPort>(); });
                       factory.registerPort("ColorGradientSourcePort", []() { return std::make_unique<ColorGradientSourcePort>(); });
                       factory.registerPort("CurveSourcePort", []() { return std::make_unique<CurveSourcePort>(); });
                       factory.registerPort("CurveTargetPort", []() { return std::make_unique<CurveTargetPort>(); });
                       factory.registerPort("BoxRegionSourcePort", []() { return std::make_unique<BoxRegionSourcePort>(); });
                       factory.registerPort("BoxRegionTargetPort", []() { return std::make_unique<BoxRegionTargetPort>(); });
                       factory.registerPort("RectRegionSourcePort", []() { return std::make_unique<RectRegionSourcePort>(); });
                       factory.registerPort("RectRegionTargetPort", []() { return std::make_unique<RectRegionTargetPort>(); });
                       factory.registerPort("VolumeSourcePort", []() { return std::make_unique<VolumeSourcePort>(); });
                       factory.registerPort("VolumeTargetPort", []() { return std::make_unique<VolumeTargetPort>(); });
                       factory.registerPort("PlanarSourcePort", []() { return std::make_unique<PlanarSourcePort>(); });
                       factory.registerPort("PlanarTargetPort", []() { return std::make_unique<PlanarTargetPort>(); });
                       factory.registerPort("NumberSourcePort", []() { return std::make_unique<NumberSourcePort>(); });
                       factory.registerPort("NumberTargetPort", []() { return std::make_unique<NumberTargetPort>(); });
                       factory.registerPort("SdfSourcePort", []() { return std::make_unique<SdfSourcePort>(); });
                       factory.registerPort("SdfAddPort", []() { return std::make_unique<SdfAddPort>(); });
                       factory.registerPort("SdfSubtractPort", []() { return std::make_unique<SdfSubtractPort>(); });
                       factory.registerPort("SdfIntersectPort", []() { return std::make_unique<SdfIntersectPort>(); });
                   });
}

CADacomb::SceneGraph::PortColorRegistry CadaverPorts::createPortColorRegistry()
{
    CADacomb::SceneGraph::PortColorRegistry registry;
    registry.registerColor("Texture", glm::u8vec4(199, 199, 41, 255));
    registry.registerColor("Text", glm::u8vec4(112, 178, 255, 255));
    registry.registerColor("SoftBody", glm::u8vec4(235, 110, 52, 255));
    registry.registerColor("CollisionShape", glm::u8vec4(235, 130, 62, 255));
    registry.registerColor("UV", glm::u8vec4(99, 99, 199, 255));
    registry.registerColor("FaceValues", glm::u8vec4(214, 112, 180, 255));
    registry.registerColor("ColorTable", glm::u8vec4(230, 145, 56, 255));
    registry.registerColor("Material", glm::u8vec4(235, 95, 130, 255));
    registry.registerColor("Skinning", glm::u8vec4(90, 190, 210, 255));
    registry.registerColor("Skeleton", glm::u8vec4(220, 210, 175, 255));
    registry.registerColor("Animation", glm::u8vec4(100, 200, 110, 255));
    registry.registerColor("JointLimit", glm::u8vec4(235, 165, 52, 255));
    registry.registerColor("JointMotor", glm::u8vec4(85, 205, 155, 255));
    registry.registerColor("JointBreak", glm::u8vec4(220, 75, 75, 255));
    registry.registerColor("Gradient", glm::u8vec4(150, 120, 255, 255));
    registry.registerColor("ColorGradient", glm::u8vec4(235, 115, 175, 255));
    registry.registerColor("Curve", glm::u8vec4(45, 200, 245, 255));
    registry.registerColor("BoxRegion", glm::u8vec4(76, 210, 242, 255));
    registry.registerColor("RectRegion", glm::u8vec4(110, 220, 195, 255));
    registry.registerColor("Volume", glm::u8vec4(96, 195, 245, 255));
    registry.registerColor("Planar", glm::u8vec4(130, 215, 175, 255));
    registry.registerColor("Number", glm::u8vec4(110, 210, 140, 255));
    registry.registerColor("Sdf", glm::u8vec4(240, 140, 65, 255));
    return registry;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

TEST_CASE("CadaverPorts/RegistersPortsAndBlenderTextureColor")
{
    CadaverPorts::registerPorts();
    CADacomb::SceneGraph::PortFactory& factory = CADacomb::SceneGraph::PortFactory::instance();
    CHECK(factory.isRegistered("OriginPort"));
    CHECK(factory.isRegistered("BasePort"));
    CHECK(factory.isRegistered("TextureSourcePort"));
    CHECK(factory.isRegistered("TextureTargetPort"));
    CHECK(factory.isRegistered("VolumeSourcePort"));
    CHECK(factory.isRegistered("VolumeTargetPort"));
    CHECK(factory.isRegistered("PlanarSourcePort"));
    CHECK(factory.isRegistered("PlanarTargetPort"));
    CHECK(factory.isRegistered("RectRegionSourcePort"));
    CHECK(factory.isRegistered("RectRegionTargetPort"));

    CADacomb::SceneGraph::PortColorRegistry registry = CadaverPorts::createPortColorRegistry();
    CHECK(registry.hasColor("Base"));
    CHECK(registry.hasColor("Texture"));
    CHECK(registry.hasColor("Volume"));
    CHECK(registry.hasColor("Planar"));
    CHECK(registry.hasColor("RectRegion"));
    CHECK(registry.getColor("Texture") == glm::u8vec4(199, 199, 41, 255));
}
#endif
