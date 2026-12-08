#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"

#include "CADacomb/Scene/SceneGraph/Port/FixedPort.h"
#include "Database/Port/CurvePort.h"
#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"
#include "Windows/ProjectExplorer/PortTag/CurvePortTag.h"
#include "Windows/ProjectExplorer/PortTag/DefaultPortTag.h"
#include "Windows/ProjectExplorer/PortTag/FaceValuesPortTag.h"
#include "Windows/ProjectExplorer/PortTag/FixedPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointLimitPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.h"
#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"
#include "Windows/ProjectExplorer/PortTag/PhysicsPortTag.h"

PortTagFactory::PortTagFactory()
{
    registerTagByClass("BasePort", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<BasePortTag>(port); });
    registerTagByClass("SingleBasePort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<BasePortTag>(port, "Attaches or links a single child asset to this joint."); });
    registerTagByClass(
      "OriginPort", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<BasePortTag>(port, "Origin connector used to mount this asset onto a parent Base port."); });
    registerTagByClass("FixedPort",
                       [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<FixedPortTag>(std::dynamic_pointer_cast<CADacomb::SceneGraph::FixedPort>(port)); });
    registerTagByClass("CurvePort", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<CurvePortTag>(std::dynamic_pointer_cast<CurvePort>(port)); });

    registerTagByType("Base", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<BasePortTag>(port); });
    registerTagByType("Physics", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<PhysicsPortTag>(port); });
    registerTagByType("FaceValues", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<FaceValuesPortTag>(port); });
    registerTagByType("JointLimit", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<JointLimitPortTag>(port); });
    registerTagByType("JointMotor", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<JointMotorPortTag>(port); });
    registerTagByType("JointBreak", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<JointBreakPortTag>(port); });
    registerTagByType(
      "Texture", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<LinkPortTag>(port, "TextureResource", "Links a Texture resource for surface rendering."); });
    registerTagByType("UV", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<LinkPortTag>(port, "UVResource", "Links UV texture coordinates to this mesh."); });
    registerTagByType("Skinning",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port)
                      { return std::make_unique<LinkPortTag>(port, "TriangulationSkinningResource", "Links skeletal skinning weights to this mesh."); });
    registerTagByType("Skeleton",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<LinkPortTag>(port, "Skeleton", "Links a Skeleton hierarchy for animation or skinning."); });
    registerTagByType("Animation",
                      [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<LinkPortTag>(port, "AnimationResource", "Links an Animation clip to this skeleton."); });
    registerTagByType("Text", [](const std::shared_ptr<CADacomb::SceneGraph::Port>& port) { return std::make_unique<LinkPortTag>(port, "TextNote", "Links a Text note resource to this asset."); });
}

PortTagFactory::~PortTagFactory() {}

void PortTagFactory::registerTagByClass(const std::string& portClassName, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&)> creator)
{
    if (creator)
    {
        classCreators[portClassName] = creator;
    }
}

void PortTagFactory::registerTagByType(const std::string& portType, std::function<std::unique_ptr<PortTag>(const std::shared_ptr<CADacomb::SceneGraph::Port>&)> creator)
{
    if (creator)
    {
        typeCreators[portType] = creator;
    }
}

std::unique_ptr<PortTag> PortTagFactory::getTag(const std::shared_ptr<CADacomb::SceneGraph::Port>& port) const
{
    auto classInst = classCreators.find(port->getClassName());
    if (classInst != classCreators.end())
    {
        return classInst->second(port);
    }

    auto typeInst = typeCreators.find(port->getType());
    if (typeInst != typeCreators.end())
    {
        return typeInst->second(port);
    }

    return std::make_unique<DefaultPortTag>(port);
}

#ifdef ISTESTPROJECT
#include "Database/Port/Target/PhysicsTargetPort.h"
#include "Database/Port/Target/TextureTargetPort.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("PortTagFactory/ResolvesSpecializedTagsAndBehavior")
{
    PortTagFactory     factory;
    SceneGraphNodeItem dummyNode;

    std::shared_ptr<CADacomb::SceneGraph::Port> curvePort = std::make_shared<CurvePort>();
    std::unique_ptr<PortTag>                    curveTag  = factory.getTag(curvePort);
    REQUIRE(curveTag->isAttachPort());
    REQUIRE(curveTag->getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Attach);
    REQUIRE(curveTag->hasContextMenu(dummyNode));
    REQUIRE(curveTag->getIconName() == "Children");
    REQUIRE(curveTag->getDescription().find("arc-length") != std::string::npos);

    std::shared_ptr<CADacomb::SceneGraph::Port> physicsPort = std::make_shared<PhysicsTargetPort>();
    std::unique_ptr<PortTag>                    physicsTag  = factory.getTag(physicsPort);
    REQUIRE_FALSE(physicsTag->isAttachPort());
    REQUIRE(physicsTag->getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Link);
    REQUIRE(physicsTag->hasContextMenu(dummyNode));
    REQUIRE(physicsTag->getIconName() == "RigidBodyResource");

    std::shared_ptr<CADacomb::SceneGraph::Port> texturePort = std::make_shared<TextureTargetPort>();
    std::unique_ptr<PortTag>                    textureTag  = factory.getTag(texturePort);
    REQUIRE_FALSE(textureTag->hasContextMenu(dummyNode));
    REQUIRE(textureTag->getIconName() == "TextureResource");
}
#endif
