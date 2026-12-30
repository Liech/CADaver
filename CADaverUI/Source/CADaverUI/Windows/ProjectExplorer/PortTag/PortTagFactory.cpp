#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"

#include "CADacomb/Scene/SceneGraph/Port/FixedPort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Geometry/Curve/CurvePort.h"
#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"
#include "Windows/ProjectExplorer/PortTag/CurvePortTag.h"
#include "Windows/ProjectExplorer/PortTag/DefaultPortTag.h"
#include "Windows/ProjectExplorer/PortTag/FaceValuesPortTag.h"
#include "Windows/ProjectExplorer/PortTag/FixedPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Geometry/CollisionShapePortTag.h"
#include "Windows/ProjectExplorer/PortTag/Geometry/CurveLinkPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Geometry/SdfPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Geometry/SoftBodyPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointLimitPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.h"
#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"
#include "Windows/ProjectExplorer/PortTag/OriginPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Resource/GradientPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Resource/MaterialPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Resource/NumberPortTag.h"

PortTagFactory::PortTagFactory()
{
    registerTagByClass("BasePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                       { return std::make_unique<BasePortTag>(port, gatedDatabase, readView); });
    registerTagByClass("SingleBasePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                       { return std::make_unique<BasePortTag>(port, gatedDatabase, readView); });
    registerTagByClass("OriginPort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                       { return std::make_unique<OriginPortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::OriginPort>(port), gatedDatabase, readView); });
    registerTagByClass("FixedPort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                       { return std::make_unique<FixedPortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::FixedPort>(port), gatedDatabase, readView); });
    registerTagByClass("CurvePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                       { return std::make_unique<CurvePortTag>(std::dynamic_pointer_cast<CurvePort>(port), gatedDatabase, readView); });

    registerTagByType("Base",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<BasePortTag>(port, gatedDatabase, readView); });
    registerTagByType("SoftBody",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<SoftBodyPortTag>(port, gatedDatabase, readView); });
    registerTagByType("CollisionShape",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<CollisionShapePortTag>(port, gatedDatabase, readView); });
    registerTagByType("FaceValues",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<FaceValuesPortTag>(port, gatedDatabase, readView); });
    registerTagByType("JointLimit",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<JointLimitPortTag>(port, gatedDatabase, readView); });
    registerTagByType("JointMotor",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<JointMotorPortTag>(port, gatedDatabase, readView); });
    registerTagByType("JointBreak",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<JointBreakPortTag>(port, gatedDatabase, readView); });
    registerTagByType("Texture",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "TextureResource", "Links a Texture resource for surface rendering.", gatedDatabase, readView); });
    registerTagByType("UV",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "UVResource", "Links UV texture coordinates to this mesh.", gatedDatabase, readView); });
    registerTagByType("Skinning",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "TriangulationSkinningResource", "Links skeletal skinning weights to this mesh.", gatedDatabase, readView); });
    registerTagByType("Skeleton",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "Skeleton", "Links a Skeleton hierarchy for animation or skinning.", gatedDatabase, readView); });
    registerTagByType("Animation",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "AnimationResource", "Links an Animation clip to this skeleton.", gatedDatabase, readView); });
    registerTagByType("Text",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "TextNote", "Links a Text note resource to this asset.", gatedDatabase, readView); });
    registerTagByType("ColorTable",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "ColorTableResource", "Links a ColorTable resource for indexed voxel coloring.", gatedDatabase, readView); });
    registerTagByType("Material",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<MaterialPortTag>(port, gatedDatabase, readView); });
    registerTagByType("BoxRegion",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "BoxRegion", "Links an orientable BoxRegion bounding box.", gatedDatabase, readView); });
    registerTagByType("RectRegion",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "RectRegion", "Links an orientable 2D RectRegion bounding rectangle.", gatedDatabase, readView); });
    registerTagByType("Volume",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "Voxel", "Links a 3D volumetric resource (SVO or SDF).", gatedDatabase, readView); });
    registerTagByType("Planar",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "TextureResource", "Links a 2D planar resource (Texture or VectorGraphics).", gatedDatabase, readView); });
    registerTagByType("Gradient",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<GradientPortTag>(port, gatedDatabase, readView); });
    registerTagByType("ColorGradient",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<LinkPortTag>(port, "ColorGradient", "Links a ColorGradient color ramp resource.", gatedDatabase, readView); });
    registerTagByType("Curve",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<CurveLinkPortTag>(port, gatedDatabase, readView); });
    registerTagByType("Number",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<NumberPortTag>(port, gatedDatabase, readView); });
    registerTagByType("Sdf",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView)
                      { return std::make_unique<SdfPortTag>(port, gatedDatabase, readView); });
}

PortTagFactory::~PortTagFactory() {}

PortTagFactory& PortTagFactory::getInstance()
{
    static PortTagFactory instance;
    return instance;
}

void PortTagFactory::registerTagByClass(const std::string&                                                                                                                  portClassName,
                                        std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectReadView&)> creator)
{
    if (creator)
    {
        classCreators[portClassName] = creator;
    }
}

void PortTagFactory::registerTagByType(const std::string&                                                                                                                  portType,
                                       std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&, const ProjectReadView&)> creator)
{
    if (creator)
    {
        typeCreators[portType] = creator;
    }
}

std::unique_ptr<PortTag> PortTagFactory::getTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase, const ProjectReadView& readView) const
{
    auto classInst = classCreators.find(port->getClassName());
    if (classInst != classCreators.end())
    {
        return classInst->second(port, gatedDatabase, readView);
    }

    auto typeInst = typeCreators.find(port->getType());
    if (typeInst != typeCreators.end())
    {
        return typeInst->second(port, gatedDatabase, readView);
    }

    return std::make_unique<DefaultPortTag>(port, gatedDatabase, readView);
}

#ifdef ISTESTPROJECT
#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "Core/Execution/GatedDatabase.h"
#include "Core/Execution/ProjectReadView.h"
#include "Physics/Joint/SingleBasePort.h"
#include "Physics/SoftBody/SoftBodyTargetPort.h"
#include "Resources/Texture/TextureTargetPort.h"

#include <catch2/catch_test_macros.hpp>
#include <limits>

TEST_CASE("PortTagFactory/SingleBasePortAndBasePortUseBasePortTagWithConnectionLimits")
{
    GatedDatabase                    gatedDatabase;
    std::unique_ptr<ProjectReadView> readView = gatedDatabase.getReadView();
    PortTagFactory                   factory;

    std::shared_ptr<CADacomb::SceneGraph::Port> basePort = std::make_shared<CADacomb::SceneGraph::BasePort>();
    std::unique_ptr<PortTag>                    baseTag  = factory.getTag(basePort, gatedDatabase, *readView);
    REQUIRE(baseTag->isAttachPort());
    REQUIRE(baseTag->getConnectionLimit() == std::numeric_limits<size_t>::max());

    std::shared_ptr<CADacomb::SceneGraph::Port> singleBasePort = std::make_shared<SingleBasePort>();
    std::unique_ptr<PortTag>                    singleBaseTag  = factory.getTag(singleBasePort, gatedDatabase, *readView);
    REQUIRE(singleBaseTag->isAttachPort());
    REQUIRE(singleBaseTag->getConnectionLimit() == 1);
}

TEST_CASE("PortTagFactory/ResolvesSpecializedTagsAndBehavior")
{
    GatedDatabase                    gatedDatabase;
    std::unique_ptr<ProjectReadView> readView = gatedDatabase.getReadView();
    PortTagFactory                   factory;

    std::shared_ptr<CADacomb::SceneGraph::Port> curvePort = std::make_shared<CurvePort>();
    std::unique_ptr<PortTag>                    curveTag  = factory.getTag(curvePort, gatedDatabase, *readView);
    REQUIRE(curveTag->isAttachPort());
    REQUIRE(curveTag->getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Attach);
    REQUIRE(curveTag->hasContextMenu());
    REQUIRE(curveTag->getIconName() == "Children");
    REQUIRE(curveTag->getDescription().find("arc-length") != std::string::npos);

    std::shared_ptr<CADacomb::SceneGraph::Port> softBodyPort = std::make_shared<SoftBodyTargetPort>();
    std::unique_ptr<PortTag>                    softBodyTag  = factory.getTag(softBodyPort, gatedDatabase, *readView);
    REQUIRE_FALSE(softBodyTag->isAttachPort());
    REQUIRE(softBodyTag->getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Link);
    REQUIRE(softBodyTag->hasContextMenu());
    REQUIRE(softBodyTag->getIconName() == "SoftBodyResource");

    std::shared_ptr<CADacomb::SceneGraph::Port> texturePort = std::make_shared<TextureTargetPort>();
    std::unique_ptr<PortTag>                    textureTag  = factory.getTag(texturePort, gatedDatabase, *readView);
    REQUIRE_FALSE(textureTag->hasContextMenu());
    REQUIRE(textureTag->getIconName() == "TextureResource");
}
#endif
