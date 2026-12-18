#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"

#include "CADacomb/Scene/SceneGraph/Port/BasePort.h"
#include "CADacomb/Scene/SceneGraph/Port/FixedPort.h"
#include "CADacomb/Scene/SceneGraph/Port/OriginPort.h"
#include "Database/Port/CurvePort.h"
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
#include "Windows/ProjectExplorer/PortTag/Number/NumberPortTag.h"
#include "Windows/ProjectExplorer/PortTag/OriginPortTag.h"
#include "Windows/ProjectExplorer/PortTag/PhysicsPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Sdf/SdfPortTag.h"

PortTagFactory::PortTagFactory()
{
    registerTagByClass("BasePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                       { return std::make_unique<BasePortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::BasePort>(port), gatedDatabase); });
    registerTagByClass("SingleBasePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                       { return std::make_unique<BasePortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::BasePort>(port), gatedDatabase); });
    registerTagByClass("OriginPort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                       { return std::make_unique<OriginPortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::OriginPort>(port), gatedDatabase); });
    registerTagByClass("FixedPort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                       { return std::make_unique<FixedPortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::FixedPort>(port), gatedDatabase); });
    registerTagByClass("CurvePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                       { return std::make_unique<CurvePortTag>(std::dynamic_pointer_cast<CurvePort>(port), gatedDatabase); });

    registerTagByType("Base",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                      { return std::make_unique<BasePortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::BasePort>(port), gatedDatabase); });
    registerTagByType("Physics", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) { return std::make_unique<PhysicsPortTag>(port, gatedDatabase); });
    registerTagByType("FaceValues", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) { return std::make_unique<FaceValuesPortTag>(port, gatedDatabase); });
    registerTagByType("JointLimit", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) { return std::make_unique<JointLimitPortTag>(port, gatedDatabase); });
    registerTagByType("JointMotor", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) { return std::make_unique<JointMotorPortTag>(port, gatedDatabase); });
    registerTagByType("JointBreak", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) { return std::make_unique<JointBreakPortTag>(port, gatedDatabase); });
    registerTagByType("Texture",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                      { return std::make_unique<LinkPortTag>(port, "TextureResource", "Links a Texture resource for surface rendering.", gatedDatabase); });
    registerTagByType("UV",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                      { return std::make_unique<LinkPortTag>(port, "UVResource", "Links UV texture coordinates to this mesh.", gatedDatabase); });
    registerTagByType("Skinning",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                      { return std::make_unique<LinkPortTag>(port, "TriangulationSkinningResource", "Links skeletal skinning weights to this mesh.", gatedDatabase); });
    registerTagByType("Skeleton",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                      { return std::make_unique<LinkPortTag>(port, "Skeleton", "Links a Skeleton hierarchy for animation or skinning.", gatedDatabase); });
    registerTagByType("Animation",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                      { return std::make_unique<LinkPortTag>(port, "AnimationResource", "Links an Animation clip to this skeleton.", gatedDatabase); });
    registerTagByType("Text",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                      { return std::make_unique<LinkPortTag>(port, "TextNote", "Links a Text note resource to this asset.", gatedDatabase); });
    registerTagByType("ColorTable",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                      { return std::make_unique<LinkPortTag>(port, "ColorTableResource", "Links a ColorTable resource for indexed voxel coloring.", gatedDatabase); });
    registerTagByType("Gradient", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) { return std::make_unique<GradientPortTag>(port, gatedDatabase); });
    registerTagByType("ColorGradient",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase)
                      { return std::make_unique<LinkPortTag>(port, "ColorGradient", "Links a ColorGradient color ramp resource.", gatedDatabase); });
    registerTagByType("Curve", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) { return std::make_unique<CurveLinkPortTag>(port, gatedDatabase); });
    registerTagByType("Number", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) { return std::make_unique<NumberPortTag>(port, gatedDatabase); });
    registerTagByType("Sdf", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) { return std::make_unique<SdfPortTag>(port, gatedDatabase); });
}

PortTagFactory::~PortTagFactory() {}

PortTagFactory& PortTagFactory::getInstance()
{
    static PortTagFactory instance;
    return instance;
}

void PortTagFactory::registerTagByClass(const std::string& portClassName, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&)> creator)
{
    if (creator)
    {
        classCreators[portClassName] = creator;
    }
}

void PortTagFactory::registerTagByType(const std::string& portType, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&, GatedDatabase&)> creator)
{
    if (creator)
    {
        typeCreators[portType] = creator;
    }
}

std::unique_ptr<PortTag> PortTagFactory::getTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port, GatedDatabase& gatedDatabase) const
{
    auto classInst = classCreators.find(port->getClassName());
    if (classInst != classCreators.end())
    {
        return classInst->second(port, gatedDatabase);
    }

    auto typeInst = typeCreators.find(port->getType());
    if (typeInst != typeCreators.end())
    {
        return typeInst->second(port, gatedDatabase);
    }

    return std::make_unique<DefaultPortTag>(port, gatedDatabase);
}

#ifdef ISTESTPROJECT
#include "Database/Port/Target/PhysicsTargetPort.h"
#include "Database/Port/Target/TextureTargetPort.h"
#include "Execution/GatedDatabase.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("PortTagFactory/ResolvesSpecializedTagsAndBehavior")
{
    GatedDatabase  gatedDatabase;
    PortTagFactory factory;

    std::shared_ptr<CADacomb::SceneGraph::Port> curvePort = std::make_shared<CurvePort>();
    std::unique_ptr<PortTag>                    curveTag  = factory.getTag(curvePort, gatedDatabase);
    REQUIRE(curveTag->isAttachPort());
    REQUIRE(curveTag->getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Attach);
    REQUIRE(curveTag->hasContextMenu());
    REQUIRE(curveTag->getIconName() == "Children");
    REQUIRE(curveTag->getDescription().find("arc-length") != std::string::npos);

    std::shared_ptr<CADacomb::SceneGraph::Port> physicsPort = std::make_shared<PhysicsTargetPort>();
    std::unique_ptr<PortTag>                    physicsTag  = factory.getTag(physicsPort, gatedDatabase);
    REQUIRE_FALSE(physicsTag->isAttachPort());
    REQUIRE(physicsTag->getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Link);
    REQUIRE(physicsTag->hasContextMenu());
    REQUIRE(physicsTag->getIconName() == "RigidBodyResource");

    std::shared_ptr<CADacomb::SceneGraph::Port> texturePort = std::make_shared<TextureTargetPort>();
    std::unique_ptr<PortTag>                    textureTag  = factory.getTag(texturePort, gatedDatabase);
    REQUIRE_FALSE(textureTag->hasContextMenu());
    REQUIRE(textureTag->getIconName() == "TextureResource");
}
#endif
