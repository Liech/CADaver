#include "Core/Database/CadaverAssetFactory.h"

#include "Resources/Gradient/ColorGradientAsset.h"
#include "CADacomb/Geometry/Triangle/Triangulation.h"
#include "CADacomb/Scene/Asset/UndoSnapshot.h"
#include "Geometry/Cad/CadAsset.h"
#include "Region/BoxRegionAsset.h"
#include "Geometry/Curve/CurveAsset.h"
#include "Geometry/Sdf/CurveSdfAsset.h"
#include "Geometry/Sdf/SdfAsset.h"
#include "Geometry/Curve/SplitCurveAsset.h"
#include "Geometry/Triangulation/TriangulationAsset.h"
#include "Geometry/Voxel/VoxelAsset1Bit.h"
#include "Geometry/Voxel/VoxelAsset8Bit.h"
#include "Resources/Gradient/GradientAsset.h"
#include "Physics/Joint/JointAsset.h"
#include "Physics/Joint/JointBreakResource.h"
#include "Physics/Joint/JointLimitResource.h"
#include "Physics/Joint/JointMotorResource.h"
#include "Workspace/SceneGraph/NodeAsset.h"
#include "Resources/Number/ConstantNumberAsset.h"
#include "Resources/Number/TimeNumberAsset.h"
#include "Animation/AnimationResource.h"
#include "Resources/ColorTable/ColorTableResource.h"
#include "Resources/Material/MaterialResource.h"
#include "Geometry/Triangulation/Attributes/FaceValuesResource.h"
#include "Physics/CollisionShape/CollisionShapeResource.h"
#include "Physics/RigidBody/RigidBodyResource.h"
#include "Physics/SoftBody/SoftBodyResource.h"
#include "Resources/Texture/TextureResource.h"
#include "Animation/Skinning/TriangulationSkinningResource.h"
#include "Geometry/Triangulation/Attributes/UVResource.h"
#include "Animation/SkeletonAsset.h"
#include "Resources/TextNote/TextNoteAsset.h"
#include "Resources/Texture/TextureAsset.h"
#include "Resources/VectorGraphics/VectorGraphicsAsset.h"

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
                       factory.registerAsset("RigidBodyResource", []() { return std::make_unique<RigidBodyResource>(); });
                       factory.registerAsset("Sdf", []() { return std::make_unique<SdfAsset>(); });
                       factory.registerAsset("CurveSdf", []() { return std::make_unique<CurveSdfAsset>(); });
                       factory.registerAsset("Skeleton", []() { return std::make_unique<SkeletonAsset>(); });
                       factory.registerAsset("SoftBodyResource", []() { return std::make_unique<SoftBodyResource>(); });
                       factory.registerAsset("SplitCurve", []() { return std::make_unique<SplitCurveAsset>(); });
                       factory.registerAsset("TextNote", []() { return std::make_unique<TextNoteAsset>(); });
                       factory.registerAsset("Texture", []() { return std::make_unique<TextureAsset>(); });
                       factory.registerAsset("TextureResource", []() { return std::make_unique<TextureResource>(); });
                       factory.registerAsset("TimeNumber", []() { return std::make_unique<TimeNumberAsset>(); });
                       factory.registerAsset("Triangulation", []() { return std::make_unique<TriangulationAsset>(); });
                       factory.registerAsset("TriangulationSkinningResource", []() { return std::make_unique<TriangulationSkinningResource>(); });
                       factory.registerAsset("UVResource", []() { return std::make_unique<UVResource>(); });
                       factory.registerAsset("VectorGraphics", []() { return std::make_unique<VectorGraphicsAsset>(); });
                       factory.registerAsset("Voxel1Bit", []() { return std::make_unique<VoxelAsset1Bit>(); });
                       factory.registerAsset("Voxel8Bit", []() { return std::make_unique<VoxelAsset8Bit>(); });
                   });
}

#ifdef ISTESTPROJECT
#include "CADacomb/Core/Binary/Storage/MemoryResourceStore.h"
#include "CADacomb/Geometry/CAD/Interface/Topology/Solid.h"
#include "CADacomb/Geometry/CAD/Sm/Kernel/KernelSm.h"
#include "CADacomb/Scene/Asset/AssetRegistry.h"
#include "CADacomb/Scene/SceneGraph/Port/PortFactory.h"
#include "CADacomb/Scene/SceneGraph/SceneGraph.h"
#include "CADacomb/Geometry/VectorGraphics/Svg/SvgReader.h"
#include "CADacomb/Geometry/Volume/MergeStrategy/MostPrevalentExceptMergeStrategy.h"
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

    auto texAsset = std::make_shared<TextureAsset>();
    texAsset->setName("TexturePart");
    texAsset->setWorldSize(glm::dvec2(2.0, 1.0));
    project.addAsset(texAsset);

    auto texResource = std::make_shared<TextureResource>();
    texResource->setName("TextureData");
    auto tex = std::make_shared<CADacomb::Texture::Texture>(2, 2, glm::u8vec4(10, 20, 30, 255));
    tex->setPixel(0, 1, glm::u8vec4(255, 0, 128, 255));
    texResource->setTexture(tex);
    project.addAsset(texResource);
    REQUIRE(project.linkTexture(texResource->getId(), texAsset->getId()));

    auto svgAsset = std::make_shared<VectorGraphicsAsset>();
    svgAsset->setName("SvgPart");
    svgAsset->setVectorGraphics(std::make_shared<CADacomb::VectorGraphics::VectorGraphics>(
      CADacomb::VectorGraphics::SvgReader::loadFromString(R"(<svg viewBox="0 0 100 50"><rect x="0" y="0" width="100" height="50"/></svg>)")));
    project.addAsset(svgAsset);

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
    CHECK(store.exists(svgAsset->getId().toString() + ".svg"));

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

    CHECK(restoredRegistry.getAssets().size() == 11);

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

    auto restoredTex = std::dynamic_pointer_cast<TextureAsset>(restoredRegistry.getAsset(texAsset->getId()).lock());
    REQUIRE(restoredTex != nullptr);
    CHECK(restoredTex->getWorldSize().x == Catch::Approx(2.0));

    auto restoredTexRes = std::dynamic_pointer_cast<TextureResource>(restoredRegistry.getAsset(texResource->getId()).lock());
    REQUIRE(restoredTexRes != nullptr);
    CHECK(restoredTexRes->getTexture().getPixel(0, 1) == glm::u8vec4(255, 0, 128, 255));

    auto restoredSvg = std::dynamic_pointer_cast<VectorGraphicsAsset>(restoredRegistry.getAsset(svgAsset->getId()).lock());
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

    CADacomb::Scene::AssetRegistry&                  registry = project.getAssetRegistry();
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
#endif
