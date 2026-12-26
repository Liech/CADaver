#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"

#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/FixedPort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Geometry/Curve/CurvePort.h"
#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"
#include "Windows/ProjectExplorer/PortTag/Curve/CurveLinkPortTag.h"
#include "Windows/ProjectExplorer/PortTag/CurvePortTag.h"
#include "Windows/ProjectExplorer/PortTag/DefaultPortTag.h"
#include "Windows/ProjectExplorer/PortTag/FaceValuesPortTag.h"
#include "Windows/ProjectExplorer/PortTag/FixedPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Gradient/GradientPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointLimitPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.h"
#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Material/MaterialPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Number/NumberPortTag.h"
#include "Windows/ProjectExplorer/PortTag/OriginPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Physics/CollisionShapePortTag.h"
#include "Windows/ProjectExplorer/PortTag/Physics/SoftBodyPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Sdf/SdfPortTag.h"

PortTagFactory::PortTagFactory()
{
    registerTagByClass("BasePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                       { return std::make_unique<BasePortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::BasePort>(port), gatedDatabase, snapshot); });
    registerTagByClass("SingleBasePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                       { return std::make_unique<BasePortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::BasePort>(port), gatedDatabase, snapshot); });
    registerTagByClass("OriginPort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                       { return std::make_unique<OriginPortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::OriginPort>(port), gatedDatabase, snapshot); });
    registerTagByClass("FixedPort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                       { return std::make_unique<FixedPortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::FixedPort>(port), gatedDatabase, snapshot); });
    registerTagByClass("CurvePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                       { return std::make_unique<CurvePortTag>(std::dynamic_pointer_cast<CurvePort>(port), gatedDatabase, snapshot); });

    registerTagByType("Base",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<BasePortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::BasePort>(port), gatedDatabase, snapshot); });
    registerTagByType("SoftBody",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<SoftBodyPortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("CollisionShape",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<CollisionShapePortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("FaceValues",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<FaceValuesPortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("JointLimit",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<JointLimitPortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("JointMotor",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<JointMotorPortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("JointBreak",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<JointBreakPortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("Texture",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<LinkPortTag>(port, "TextureResource", "Links a Texture resource for surface rendering.", gatedDatabase, snapshot); });
    registerTagByType("UV",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<LinkPortTag>(port, "UVResource", "Links UV texture coordinates to this mesh.", gatedDatabase, snapshot); });
    registerTagByType("Skinning",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<LinkPortTag>(port, "TriangulationSkinningResource", "Links skeletal skinning weights to this mesh.", gatedDatabase, snapshot); });
    registerTagByType("Skeleton",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<LinkPortTag>(port, "Skeleton", "Links a Skeleton hierarchy for animation or skinning.", gatedDatabase, snapshot); });
    registerTagByType("Animation",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<LinkPortTag>(port, "AnimationResource", "Links an Animation clip to this skeleton.", gatedDatabase, snapshot); });
    registerTagByType("Text",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<LinkPortTag>(port, "TextNote", "Links a Text note resource to this asset.", gatedDatabase, snapshot); });
    registerTagByType("ColorTable",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<LinkPortTag>(port, "ColorTableResource", "Links a ColorTable resource for indexed voxel coloring.", gatedDatabase, snapshot); });
    registerTagByType("Material",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<MaterialPortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("BoxRegion",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<LinkPortTag>(port, "BoxRegion", "Links an orientable BoxRegion bounding box.", gatedDatabase, snapshot); });
    registerTagByType("Gradient",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<GradientPortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("ColorGradient",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<LinkPortTag>(port, "ColorGradient", "Links a ColorGradient color ramp resource.", gatedDatabase, snapshot); });
    registerTagByType("Curve",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<CurveLinkPortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("Number",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<NumberPortTag>(port, gatedDatabase, snapshot); });
    registerTagByType("Sdf",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot)
                      { return std::make_unique<SdfPortTag>(port, gatedDatabase, snapshot); });
}

PortTagFactory::~PortTagFactory() {}

PortTagFactory& PortTagFactory::getInstance()
{
    static PortTagFactory instance;
    return instance;
}

void PortTagFactory::registerTagByClass(const std::string&                                                                                                                  portClassName,
                                        std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectSnapshot&)> creator)
{
    if (creator)
    {
        classCreators[portClassName] = creator;
    }
}

void PortTagFactory::registerTagByType(const std::string&                                                                                                                  portType,
                                       std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectSnapshot&)> creator)
{
    if (creator)
    {
        typeCreators[portType] = creator;
    }
}

std::unique_ptr<PortTag> PortTagFactory::getTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectSnapshot& snapshot) const
{
    auto classInst = classCreators.find(port->getClassName());
    if (classInst != classCreators.end())
    {
        return classInst->second(port, gatedDatabase, snapshot);
    }

    auto typeInst = typeCreators.find(port->getType());
    if (typeInst != typeCreators.end())
    {
        return typeInst->second(port, gatedDatabase, snapshot);
    }

    return std::make_unique<DefaultPortTag>(port, gatedDatabase, snapshot);
}

#ifdef ISTESTPROJECT
#include "Physics/SoftBody/SoftBodyTargetPort.h"
#include "Resources/Texture/TextureTargetPort.h"
#include "Core/Execution/GatedDatabase.h"
#include "CADaverClient/Snapshot/ProjectSnapshot.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("PortTagFactory/ResolvesSpecializedTagsAndBehavior")
{
    GatedDatabase   gatedDatabase;
    ProjectSnapshot snapshot;
    PortTagFactory  factory;

    std::shared_ptr<CADacomb::SceneGraph::Port> curvePort = std::make_shared<CurvePort>();
    std::unique_ptr<PortTag>                    curveTag  = factory.getTag(curvePort, gatedDatabase, snapshot);
    REQUIRE(curveTag->isAttachPort());
    REQUIRE(curveTag->getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Attach);
    REQUIRE(curveTag->hasContextMenu());
    REQUIRE(curveTag->getIconName() == "Children");
    REQUIRE(curveTag->getDescription().find("arc-length") != std::string::npos);

    std::shared_ptr<CADacomb::SceneGraph::Port> softBodyPort = std::make_shared<SoftBodyTargetPort>();
    std::unique_ptr<PortTag>                    softBodyTag  = factory.getTag(softBodyPort, gatedDatabase, snapshot);
    REQUIRE_FALSE(softBodyTag->isAttachPort());
    REQUIRE(softBodyTag->getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Link);
    REQUIRE(softBodyTag->hasContextMenu());
    REQUIRE(softBodyTag->getIconName() == "SoftBodyResource");

    std::shared_ptr<CADacomb::SceneGraph::Port> texturePort = std::make_shared<TextureTargetPort>();
    std::unique_ptr<PortTag>                    textureTag  = factory.getTag(texturePort, gatedDatabase, snapshot);
    REQUIRE_FALSE(textureTag->hasContextMenu());
    REQUIRE(textureTag->getIconName() == "TextureResource");
}
#endif
