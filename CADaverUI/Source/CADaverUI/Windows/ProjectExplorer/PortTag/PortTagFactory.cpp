#include "Windows/ProjectExplorer/PortTag/PortTagFactory.h"

#include "Windows/ProjectExplorer/PortTag/BasePortTag.h"
#include "Windows/ProjectExplorer/PortTag/CurvePortTag.h"
#include "Windows/ProjectExplorer/PortTag/FaceValuesPortTag.h"
#include "Windows/ProjectExplorer/PortTag/FixedPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointBreakPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointLimitPortTag.h"
#include "Windows/ProjectExplorer/PortTag/Joint/JointMotorPortTag.h"
#include "Windows/ProjectExplorer/PortTag/LinkPortTag.h"
#include "Windows/ProjectExplorer/PortTag/PhysicsPortTag.h"
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphPortItem.h"

PortTagFactory::PortTagFactory()
{
    registerTagByClass("BasePort", []() { return std::make_unique<BasePortTag>(); });
    registerTagByClass("SingleBasePort", []() { return std::make_unique<BasePortTag>("Attaches or links a single child asset to this joint."); });
    registerTagByClass("OriginPort", []() { return std::make_unique<BasePortTag>("Origin connector used to mount this asset onto a parent Base port."); });
    registerTagByClass("FixedPort", []() { return std::make_unique<FixedPortTag>(); });
    registerTagByClass("CurvePort", []() { return std::make_unique<CurvePortTag>(); });

    registerTagByType("Base", []() { return std::make_unique<BasePortTag>(); });
    registerTagByType("Physics", []() { return std::make_unique<PhysicsPortTag>(); });
    registerTagByType("FaceValues", []() { return std::make_unique<FaceValuesPortTag>(); });
    registerTagByType("JointLimit", []() { return std::make_unique<JointLimitPortTag>(); });
    registerTagByType("JointMotor", []() { return std::make_unique<JointMotorPortTag>(); });
    registerTagByType("JointBreak", []() { return std::make_unique<JointBreakPortTag>(); });
    registerTagByType("Texture", []() { return std::make_unique<LinkPortTag>("TextureResource", "Links a Texture resource for surface rendering."); });
    registerTagByType("UV", []() { return std::make_unique<LinkPortTag>("UVResource", "Links UV texture coordinates to this mesh."); });
    registerTagByType("Skinning", []() { return std::make_unique<LinkPortTag>("TriangulationSkinningResource", "Links skeletal skinning weights to this mesh."); });
    registerTagByType("Skeleton", []() { return std::make_unique<LinkPortTag>("Skeleton", "Links a Skeleton hierarchy for animation or skinning."); });
    registerTagByType("Animation", []() { return std::make_unique<LinkPortTag>("AnimationResource", "Links an Animation clip to this skeleton."); });
    registerTagByType("Text", []() { return std::make_unique<LinkPortTag>("TextNote", "Links a Text note resource to this asset."); });
}

PortTagFactory::~PortTagFactory() {}

void PortTagFactory::registerTagByClass(const std::string& portClassName, std::function<std::unique_ptr<PortTag>()> creator)
{
    if (creator)
    {
        classTags[portClassName] = creator();
    }
}

void PortTagFactory::registerTagByType(const std::string& portType, std::function<std::unique_ptr<PortTag>()> creator)
{
    if (creator)
    {
        typeTags[portType] = creator();
    }
}

const PortTag& PortTagFactory::getTag(const SceneGraphPortItem& port) const
{
    auto classInst = classTags.find(port.getClassName());
    if (classInst != classTags.end())
    {
        return *classInst->second;
    }

    auto typeInst = typeTags.find(port.getType());
    if (typeInst != typeTags.end())
    {
        return *typeInst->second;
    }

    return defaultTag;
}

#ifdef ISTESTPROJECT
#include "Windows/ProjectExplorer/SceneGraph/SceneGraphNodeItem.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("PortTagFactory/ResolvesSpecializedTagsAndBehavior")
{
    PortTagFactory     factory;
    SceneGraphNodeItem dummyNode;

    SceneGraphPortItem curvePort;
    curvePort.setClassName("CurvePort");
    curvePort.setType("Base");
    curvePort.setMaxAttachments(10);
    const PortTag& curveTag = factory.getTag(curvePort);
    REQUIRE(curveTag.isAttachPort());
    REQUIRE(curveTag.getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Attach);
    REQUIRE(curveTag.shouldDisplay(curvePort, 0, true));
    REQUIRE_FALSE(curveTag.shouldDisplay(curvePort, 0, false));
    REQUIRE(curveTag.hasContextMenu(dummyNode, curvePort));
    REQUIRE(curveTag.getIconName() == "Children");
    REQUIRE(curveTag.getDescription(curvePort).find("arc-length") != std::string::npos);

    SceneGraphPortItem physicsPort;
    physicsPort.setClassName("LinkPort");
    physicsPort.setType("Physics");
    physicsPort.setMaxLinks(1);
    const PortTag& physicsTag = factory.getTag(physicsPort);
    REQUIRE_FALSE(physicsTag.isAttachPort());
    REQUIRE(physicsTag.getConnectionMode() == CADacomb::SceneGraph::ConnectionMode::Link);
    REQUIRE(physicsTag.hasContextMenu(dummyNode, physicsPort));
    REQUIRE(physicsTag.getIconName() == "RigidBodyResource");

    SceneGraphPortItem texturePort;
    texturePort.setClassName("LinkPort");
    texturePort.setType("Texture");
    const PortTag& textureTag = factory.getTag(texturePort);
    REQUIRE_FALSE(textureTag.hasContextMenu(dummyNode, texturePort));
    REQUIRE(textureTag.getIconName() == "TextureResource");

    SceneGraphPortItem unknownPort;
    unknownPort.setClassName("CustomPort");
    unknownPort.setType("CustomType");
    const PortTag& fallbackTag = factory.getTag(unknownPort);
    REQUIRE_FALSE(fallbackTag.isAttachPort());
    REQUIRE_FALSE(fallbackTag.hasContextMenu(dummyNode, unknownPort));
    REQUIRE(fallbackTag.getIconName() == "Default");
    REQUIRE(fallbackTag.getDescription(unknownPort) == "Connects compatible CustomType ports.");
}
#endif
