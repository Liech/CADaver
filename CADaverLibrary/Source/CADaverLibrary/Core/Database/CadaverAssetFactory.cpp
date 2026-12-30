#include "Core/Database/CadaverAssetFactory.h"

#include "Animation/AnimationResource.h"
#include "Animation/SkeletonAsset.h"
#include "Animation/Skinning/TriangulationSkinningResource.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Scene/Asset/UndoSnapshot.h"
#include "Geometry/Cad/CadAsset.h"
#include "Geometry/Curve/CurveAsset.h"
#include "Geometry/Curve/SplitCurveAsset.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include "Geometry/Triangulation/Attributes/UVResource.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include "Physics/CollisionShape/CollisionShapeResource.h"
#include "Physics/Joint/JointAsset.h"
#include "Physics/Joint/JointBreakResource.h"
#include "Physics/Joint/JointLimitResource.h"
#include "Physics/Joint/JointMotorResource.h"
#include "Physics/RigidBody/RigidBodyAsset.h"
#include "Physics/SoftBody/SoftBodyResource.h"
#include "Region/BoxRegionAsset.h"
#include "Region/Rect/RectRegionAsset.h"
#include "Resources/ColorTable/ColorTableResource.h"
#include "Resources/Gradient/ColorGradientAsset.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Resources/Material/MaterialResource.h"
#include "Resources/Number/ConstantNumberAsset.h"
#include "Resources/Number/TimeNumberAsset.h"
#include "Resources/TextNote/TextNoteAsset.h"
#include "Resources/Texture/TextureResource.h"
#include "Resources/VectorGraphics/VectorGraphicsResource.h"
#include "Workspace/SceneGraph/NodeAsset.h"

#include <mutex>

CadaverAssetFactory::CadaverAssetFactory() {}

CadaverAssetFactory::~CadaverAssetFactory() {}

void CadaverAssetFactory::registerAssets()
{
    static std::once_flag onceFlag;
    std::call_once(onceFlag,
                   []()
                   {
                       CADacomb::Scene::AssetFactory& factory = CADacomb::Scene::AssetFactory::instance();
                       factory.registerAsset("AnimationResource", []() { return std::make_unique<AnimationResource>(); });
                       factory.registerAsset("BoxRegion", []() { return std::make_unique<BoxRegionAsset>(); });
                       factory.registerAsset("Cad", []() { return std::make_unique<CadAsset>(); });
                       factory.registerAsset("ColorGradient", []() { return std::make_unique<ColorGradientAsset>(); });
                       factory.registerAsset("CollisionShapeResource", []() { return std::make_unique<CollisionShapeResource>(); });
                       factory.registerAsset("ColorTableResource", []() { return std::make_unique<ColorTableResource>(); });
                       factory.registerAsset("ConstantNumber", []() { return std::make_unique<ConstantNumberAsset>(); });
                       factory.registerAsset("Curve", []() { return std::make_unique<CurveAsset>(); });
                       factory.registerAsset("FaceValuesResource", []() { return std::make_unique<FaceValuesResource>(); });
                       factory.registerAsset("Gradient", []() { return std::make_unique<GradientAsset>(); });
                       factory.registerAsset("Joint", []() { return std::make_unique<JointAsset>(); });
                       factory.registerAsset("JointBreakResource", []() { return std::make_unique<JointBreakResource>(); });
                       factory.registerAsset("JointLimitResource", []() { return std::make_unique<JointLimitResource>(); });
                       factory.registerAsset("JointMotorResource", []() { return std::make_unique<JointMotorResource>(); });
                       factory.registerAsset("MaterialResource", []() { return std::make_unique<MaterialResource>(); });
                       factory.registerAsset("Node", []() { return std::make_unique<NodeAsset>(); });
                       factory.registerAsset("RectRegion", []() { return std::make_unique<RectRegionAsset>(); });
                       factory.registerAsset("RigidBody", []() { return std::make_unique<RigidBodyAsset>(); });
                       factory.registerAsset("Sdf", []() { return std::make_unique<SdfAsset>(); });
                       factory.registerAsset("CurveSdf", []() { return std::make_unique<CurveSdfAsset>(); });
                       factory.registerAsset("Skeleton", []() { return std::make_unique<SkeletonAsset>(); });
                       factory.registerAsset("SoftBodyResource", []() { return std::make_unique<SoftBodyResource>(); });
                       factory.registerAsset("SplitCurve", []() { return std::make_unique<SplitCurveAsset>(); });
                       factory.registerAsset("TextNote", []() { return std::make_unique<TextNoteAsset>(); });
                       factory.registerAsset("TextureResource", []() { return std::make_unique<TextureResource>(); });
                       factory.registerAsset("TimeNumber", []() { return std::make_unique<TimeNumberAsset>(); });
                       factory.registerAsset("Triangulation", []() { return std::make_unique<TriangulationAsset>(); });
                       factory.registerAsset("TriangulationSkinningResource", []() { return std::make_unique<TriangulationSkinningResource>(); });
                       factory.registerAsset("UVResource", []() { return std::make_unique<UVResource>(); });
                       factory.registerAsset("VectorGraphicsResource", []() { return std::make_unique<VectorGraphicsResource>(); });
                       factory.registerAsset("Voxel1Bit", []() { return std::make_unique<VoxelAsset1Bit>(); });
                       factory.registerAsset("Voxel8Bit", []() { return std::make_unique<VoxelAsset8Bit>(); });
                   });
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADacomb/Geometry/VectorGraphics/Svg/SvgReader.h"
#include "CADacomb/Geometry/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"
#include "CADacomb/Scene/Asset/AssetRegistry.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "Core/Database/CadaverPorts.h"
#include "Core/Database/Project.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_CASE("CadaverAssetFactory/RegistryRoundTripAllAssetTypes")
{
    Project project;

    auto tri      = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0) };
    tri->indices  = { 0, 1, 2 };
    auto triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("TriPart");
    triAsset->setTriangulation(std::move(tri));
    triAsset->setVisible(false);
    project.addAsset(triAsset);
    glm::dmat4 triTransform = glm::translate(glm::dmat4(1.0), glm::dvec3(1.0, 2.0, 3.0));
    REQUIRE(project.setAssetTransformation(triAsset->getId(), triTransform));

    auto faceValues = std::make_shared<FaceValuesResource>();
    faceValues->setName("Clusters");
    faceValues->setValues({ { { "cluster", 7 } } });
    faceValues->setFaceValueIndices({ 0 });
    project.addAsset(faceValues);
    REQUIRE(project.linkResource(triAsset->getId(), faceValues->getId(), "FaceValues"));

    CADacomb::CAD::KernelSm kernel;
    auto                    cadAsset = std::make_shared<CadAsset>();
    cadAsset->setName("CadPart");
    cadAsset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(kernel.getShapeBuilder().createBox(glm::dvec3(0.0), glm::dvec3(1.0, 2.0, 3.0))));
    project.addAsset(cadAsset);
    glm::dmat4 cadTransform = glm::translate(glm::dmat4(1.0), glm::dvec3(4.0, 5.0, 6.0));
    REQUIRE(project.setAssetTransformation(cadAsset->getId(), cadTransform));

    auto svo = std::make_unique<CADacomb::SVO<bool>>(8, false);
    svo->setVoxel(glm::ivec3(1, 2, 3), true);
    auto voxelAsset = std::make_shared<VoxelAsset1Bit>();
    voxelAsset->setName("VoxelPart");
    voxelAsset->setSVO(std::move(svo));
    voxelAsset->setAABB(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));
    project.addAsset(voxelAsset);

    auto svo8 = std::make_unique<CADacomb::SVO<uint8_t>>(8, static_cast<uint8_t>(0), CADacomb::MostPrevalentExceptMergeStrategy<uint8_t, 0>::instance());
    svo8->setVoxel(glm::ivec3(2, 1, 0), static_cast<uint8_t>(7));
    auto voxel8Asset = std::make_shared<VoxelAsset8Bit>();
    voxel8Asset->setName("Voxel8Part");
    voxel8Asset->setSVO(std::move(svo8));
    voxel8Asset->setAABB(CADacomb::AABB3(glm::dvec3(0.0), glm::dvec3(8.0)));
    project.addAsset(voxel8Asset);

    auto              sdfAsset = std::make_shared<SdfAsset>();
    CADacomb::Formula formula;
    formula.setName("sphereField");
    formula.setInputCount(3);
    formula.setOutputCount(1);
    formula.setExpression("output[0] = length(float3(input[0], input[1], input[2])) - 0.5;");
    sdfAsset->setName("SdfPart");
    sdfAsset->setFormula(formula);
    sdfAsset->setAABB(CADacomb::AABB3(glm::dvec3(-2.0), glm::dvec3(2.0)));
    project.addAsset(sdfAsset);

    auto rectTex = std::make_shared<RectRegionAsset>();
    rectTex->setName("TextureRegion");
    rectTex->setBounds(AABB2(glm::dvec2(-1.0, -0.5), glm::dvec2(1.0, 0.5)));
    project.addAsset(rectTex);

    auto texResource = std::make_shared<TextureResource>();
    texResource->setName("TextureData");
    auto tex = std::make_shared<CADacomb::Texture::Texture>(2, 2, glm::u8vec4(10, 20, 30, 255));
    tex->setPixel(0, 1, glm::u8vec4(255, 0, 128, 255));
    texResource->setTexture(tex);
    project.addAsset(texResource);
    REQUIRE(project.linkResource(rectTex->getId(), texResource->getId(), "Planar"));

    auto rectSvg = std::make_shared<RectRegionAsset>();
    rectSvg->setName("SvgRegion");
    rectSvg->setBounds(AABB2(glm::dvec2(-1.0, -0.5), glm::dvec2(1.0, 0.5)));
    project.addAsset(rectSvg);

    auto svgResource = std::make_shared<VectorGraphicsResource>();
    svgResource->setName("SvgPart");
    svgResource->setVectorGraphics(std::make_shared<CADacomb::VectorGraphics::VectorGraphics>(
      CADacomb::VectorGraphics::SvgReader::loadFromString(R"(<svg viewBox="0 0 100 50"><rect x="0" y="0" width="100" height="50"/></svg>)")));
    project.addAsset(svgResource);
    REQUIRE(project.linkResource(rectSvg->getId(), svgResource->getId(), "Planar"));

    auto noteAsset = std::make_shared<TextNoteAsset>();
    noteAsset->setName("ClusterNote");
    noteAsset->setText("Cluster note");
    project.addAsset(noteAsset);

    CADacomb::MemoryResourceStore store;
    nlohmann::json                registryJson = project.getAssetRegistry().toJson(store);
    nlohmann::json                graphJson    = project.getSceneGraph().lock()->toJson();

    CHECK(store.getSizeInBytes() > 0);
    CHECK(store.exists(triAsset->getId().toString() + ".stl"));
    CHECK(store.exists(cadAsset->getId().toString() + ".step"));
    CHECK(store.exists(voxelAsset->getId().toString() + ".cadacombsvo"));
    CHECK(store.exists(texResource->getId().toString() + ".png"));
    CHECK(store.exists(svgResource->getId().toString() + ".svg"));

    CadaverAssetFactory::registerAssets();
    CadaverPorts::registerPorts();
    auto restoredGraph = std::make_shared<CADacomb::SceneGraph::SceneGraph>();
    restoredGraph->getAssets().fromJson(registryJson, store);
    restoredGraph->fromJson(graphJson);
    for (const std::shared_ptr<CADacomb::Scene::Asset>& entry : restoredGraph->getAssets().getAssets())
    {
        entry->setSceneGraph(restoredGraph);
    }
    CADacomb::Scene::AssetRegistry& restoredRegistry = restoredGraph->getAssets();

    CHECK(restoredRegistry.getAssets().size() == 12);

    auto restoredTri = std::dynamic_pointer_cast<TriangulationAsset>(restoredRegistry.getAsset(triAsset->getId()).lock());
    REQUIRE(restoredTri != nullptr);
    CHECK(restoredTri->getVisible() == false);
    CHECK(restoredTri->getWorldTransform() == triTransform);

    auto restoredFaceValues = std::dynamic_pointer_cast<FaceValuesResource>(restoredRegistry.getAsset(faceValues->getId()).lock());
    REQUIRE(restoredFaceValues != nullptr);
    CHECK(restoredFaceValues->getValues()[0].at("cluster").get<int>() == 7);

    auto restoredNote = std::dynamic_pointer_cast<TextNoteAsset>(restoredRegistry.getAsset(noteAsset->getId()).lock());
    REQUIRE(restoredNote != nullptr);
    CHECK(restoredNote->getText() == "Cluster note");

    auto restoredCad = std::dynamic_pointer_cast<CadAsset>(restoredRegistry.getAsset(cadAsset->getId()).lock());
    REQUIRE(restoredCad != nullptr);
    CHECK(restoredCad->getWorldTransform() == cadTransform);
    CHECK(restoredCad->getCadShape().getAABB().getMax().z == Catch::Approx(3.0).margin(1e-4));

    auto restoredVoxel = std::dynamic_pointer_cast<VoxelAsset1Bit>(restoredRegistry.getAsset(voxelAsset->getId()).lock());
    REQUIRE(restoredVoxel != nullptr);
    CHECK(restoredVoxel->getSVO().getVoxel(glm::ivec3(1, 2, 3)));

    auto restoredVoxel8 = std::dynamic_pointer_cast<VoxelAsset8Bit>(restoredRegistry.getAsset(voxel8Asset->getId()).lock());
    REQUIRE(restoredVoxel8 != nullptr);
    CHECK(restoredVoxel8->getSVO().getVoxel(glm::ivec3(2, 1, 0)) == 7u);

    auto restoredSdf = std::dynamic_pointer_cast<SdfAsset>(restoredRegistry.getAsset(sdfAsset->getId()).lock());
    REQUIRE(restoredSdf != nullptr);
    CHECK(restoredSdf->getFormula().getName() == "sphereField");

    auto restoredRectTex = std::dynamic_pointer_cast<RectRegionAsset>(restoredRegistry.getAsset(rectTex->getId()).lock());
    REQUIRE(restoredRectTex != nullptr);
    CHECK(restoredRectTex->getBounds().getSize().x == Catch::Approx(2.0));

    auto restoredTexRes = std::dynamic_pointer_cast<TextureResource>(restoredRegistry.getAsset(texResource->getId()).lock());
    REQUIRE(restoredTexRes != nullptr);
    CHECK(restoredTexRes->getTexture().getPixel(0, 1) == glm::u8vec4(255, 0, 128, 255));

    auto restoredSvg = std::dynamic_pointer_cast<VectorGraphicsResource>(restoredRegistry.getAsset(svgResource->getId()).lock());
    REQUIRE(restoredSvg != nullptr);
    CHECK_FALSE(restoredSvg->getVectorGraphics().isEmpty());
}

TEST_CASE("CadaverAssetFactory/UndoSnapshotZeroOneAndAllAssets")
{
    Project project;

    auto tri      = std::make_unique<CADacomb::Triangulation>();
    tri->vertices = { glm::dvec3(0.0, 0.0, 0.0), glm::dvec3(1.0, 0.0, 0.0), glm::dvec3(0.0, 1.0, 0.0) };
    tri->indices  = { 0, 1, 2 };
    auto triAsset = std::make_shared<TriangulationAsset>();
    triAsset->setName("TriOne");
    triAsset->setTriangulation(std::move(tri));
    project.addAsset(triAsset);

    CADacomb::CAD::KernelSm kernel;
    auto                    cadAsset = std::make_shared<CadAsset>();
    cadAsset->setName("CadTwo");
    cadAsset->setCadShape(std::shared_ptr<CADacomb::CAD::Shape>(kernel.getShapeBuilder().createBox(glm::dvec3(0.0), glm::dvec3(2.0))));
    project.addAsset(cadAsset);

    glm::dmat4 initialTriTf = glm::translate(glm::dmat4(1.0), glm::dvec3(1.0, 0.0, 0.0));
    REQUIRE(project.setAssetTransformation(triAsset->getId(), initialTriTf));

    CADacomb::Scene::AssetRegistry&                   registry = project.getAssetRegistry();
    std::shared_ptr<CADacomb::SceneGraph::SceneGraph> graph    = project.getSceneGraph().lock();
    CadaverAssetFactory::registerAssets();
    CadaverPorts::registerPorts();

    // 0 assets: graph-only snapshot
    CADacomb::Scene::UndoSnapshot graphSnapshot = CADacomb::Scene::UndoSnapshot::capture(registry, *graph);
    CHECK(graphSnapshot.getAssetCount() == 0);
    glm::dmat4 movedTriTf = glm::translate(glm::dmat4(1.0), glm::dvec3(9.0, 8.0, 7.0));
    REQUIRE(project.setAssetTransformation(triAsset->getId(), movedTriTf));
    graphSnapshot.restore(registry, graph);
    project.bindSceneGraphToAssets();
    CHECK(triAsset->getWorldTransform() == initialTriTf);

    // 1 asset: graph + single removed asset
    CADacomb::Scene::UndoSnapshot singleSnapshot = CADacomb::Scene::UndoSnapshot::capture(registry, *graph, { triAsset->getId() });
    CHECK(singleSnapshot.getAssetCount() == 1);
    project.removeAsset(triAsset->getId());
    CHECK_FALSE(project.hasAsset(triAsset->getId()));
    singleSnapshot.restore(registry, graph);
    project.bindSceneGraphToAssets();
    REQUIRE(project.hasAsset(triAsset->getId()));
    CHECK(project.getAsset(triAsset->getId())->getWorldTransform() == initialTriTf);
    CHECK(project.getAsset(cadAsset->getId()).get() == cadAsset.get());

    // n assets: full snapshot
    CADacomb::Scene::UndoSnapshot fullSnapshot = CADacomb::Scene::UndoSnapshot::captureFull(registry, *graph);
    CHECK(fullSnapshot.getAssetCount() == 3);
    project.removeAsset(cadAsset->getId());
    CHECK(project.getAssetCount() == 1);
    fullSnapshot.restore(registry, graph);
    project.bindSceneGraphToAssets();
    CHECK(project.getAssetCount() == 2);
    CHECK(project.hasAsset(cadAsset->getId()));
}

TEST_CASE("CadaverAssetFactory/AllRegisteredAssetTypesToAPIAndInspect")
{
    CadaverAssetFactory::registerAssets();

    const std::vector<std::string> allTypes = {
        "AnimationResource",
        "BoxRegion",
        "Cad",
        "ColorGradient",
        "CollisionShapeResource",
        "ColorTableResource",
        "ConstantNumber",
        "Curve",
        "FaceValuesResource",
        "Gradient",
        "Joint",
        "JointBreakResource",
        "JointLimitResource",
        "JointMotorResource",
        "MaterialResource",
        "Node",
        "RectRegion",
        "RigidBody",
        "Sdf",
        "CurveSdf",
        "Skeleton",
        "SoftBodyResource",
        "SplitCurve",
        "TextNote",
        "TextureResource",
        "TimeNumber",
        "Triangulation",
        "TriangulationSkinningResource",
        "UVResource",
        "VectorGraphicsResource",
        "Voxel1Bit",
        "Voxel8Bit",
    };

    for (const std::string& typeName : allTypes)
    {
        CAPTURE(typeName);
        std::shared_ptr<CADacomb::Scene::Asset> baseAsset(CADacomb::Scene::AssetFactory::instance().create(typeName));
        REQUIRE(baseAsset != nullptr);

        auto asset = std::dynamic_pointer_cast<Asset>(baseAsset);
        REQUIRE(asset != nullptr);

        const std::string initialName = "Test_" + typeName;
        asset->setName(initialName);

        Polyglot::Node api = asset->toAPI();
        REQUIRE(api.isMap());
        REQUIRE(api.contains("getId"));
        REQUIRE(api.contains("getName"));
        REQUIRE(api.contains("getType"));
        REQUIRE(api.contains("getDescription"));
        REQUIRE(api.contains("getVisible"));
        REQUIRE(api.contains("getRevision"));
        REQUIRE(api.contains("getSizeInBytes"));
        REQUIRE(api.contains("hasVisualRepresentation"));
        REQUIRE(api.contains("getWorldTransform"));
        REQUIRE(api.contains("getPorts"));

        CHECK(api["getId"].asFunction()(Polyglot::Node()).asString() == asset->getId().toString());
        CHECK(api["getName"].asFunction()(Polyglot::Node()).asString() == initialName);
        CHECK(api["getType"].asFunction()(Polyglot::Node()).asString() == asset->getType());
        CHECK(api["getVisible"].asFunction()(Polyglot::Node()).asBool() == true);
        CHECK(api["getSizeInBytes"].asFunction()(Polyglot::Node()).asInt64() >= 0);

        REQUIRE_NOTHROW(api.toJson().dump());

        Polyglot::Node ports = api["getPorts"].asFunction()(Polyglot::Node());
        REQUIRE(ports.isArray());
        for (const Polyglot::Node& portApi : ports.asArray())
        {
            REQUIRE(portApi.contains("inspect"));
            Polyglot::Node inspectedPort = portApi["inspect"].asFunction()(Polyglot::Node());
            REQUIRE(inspectedPort.isMap());
            REQUIRE_NOTHROW(inspectedPort.toJson().dump());
        }

        const std::string updatedName = "Updated_" + typeName;
        asset->setName(updatedName);
        CHECK(api["getName"].asFunction()(Polyglot::Node()).asString() == updatedName);
    }

    auto numAsset = std::make_shared<ConstantNumberAsset>();
    numAsset->setValue(3.25);
    Polyglot::Node numApi = numAsset->toAPI();
    REQUIRE(numApi.contains("getValue"));
    CHECK(numApi["getValue"].asFunction()(Polyglot::Node()).asDouble() == Catch::Approx(3.25));

    auto matAsset = std::make_shared<MaterialResource>();
    matAsset->setIndex(12u);
    Polyglot::Node matApi = matAsset->toAPI();
    REQUIRE(matApi.contains("getIndex"));
    CHECK(matApi["getIndex"].asFunction()(Polyglot::Node()).asInt64() == 12);

    auto noteAsset = std::make_shared<TextNoteAsset>();
    noteAsset->setText("Hello API");
    Polyglot::Node noteApi = noteAsset->toAPI();
    REQUIRE(noteApi.contains("getText"));
    CHECK(noteApi["getText"].asFunction()(Polyglot::Node()).asString() == "Hello API");

    auto boxAsset = std::make_shared<BoxRegionAsset>();
    boxAsset->setBounds(CADacomb::AABB3(glm::dvec3(-2.0, -3.0, -4.0), glm::dvec3(2.0, 3.0, 4.0)));
    Polyglot::Node boxApi = boxAsset->toAPI();
    REQUIRE(boxApi.contains("getBounds"));
    Polyglot::Node bounds = boxApi["getBounds"].asFunction()(Polyglot::Node());
    CHECK(bounds["min"].asArray()[0].asDouble() == Catch::Approx(-2.0));
    CHECK(bounds["max"].asArray()[2].asDouble() == Catch::Approx(4.0));

    auto rectAsset = std::make_shared<RectRegionAsset>();
    rectAsset->setBounds(AABB2(glm::dvec2(-1.5, -2.5), glm::dvec2(3.5, 4.5)));
    Polyglot::Node rectApi = rectAsset->toAPI();
    REQUIRE(rectApi.contains("getBounds"));
    Polyglot::Node rectBounds = rectApi["getBounds"].asFunction()(Polyglot::Node());
    CHECK(rectBounds["min"].asArray()[0].asDouble() == Catch::Approx(-1.5));
    CHECK(rectBounds["max"].asArray()[1].asDouble() == Catch::Approx(4.5));

    auto           rbAsset = std::make_shared<RigidBodyAsset>(true);
    Polyglot::Node rbApi   = rbAsset->toAPI();
    REQUIRE(rbApi.contains("isStatic"));
    CHECK(rbApi["isStatic"].asFunction()(Polyglot::Node()).asBool() == true);
}
#endif
